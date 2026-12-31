// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "structureview.h"

#include "clipboard.h"
#include "drawing.h"
#include "loadvalue.h"
#include "resultpixmap.h"
#include "toolcursors.h"
#include "unitsettings.h"

#include <QGuiApplication>
#include <QStyleHints>

const double zoomfactor = 1.2;
const double maxZoomfactor = 100000.0;
const double minZoomfactor = 0.1;

const QTransform startView(0.08, 0, 0, 0.08, -0.3, -0.3); // the origin is in the upper left

static void fuzzyNull(QPointF *p)
{
    if(qFuzzyIsNull(p->x()))
        p->setX(0);
    if(qFuzzyIsNull(p->y()))
        p->setY(0);
}

structureView::structureView(Structure *tw, startedObject *started, int number, QObject *parent) :
    drawingView(parent),
    tw(tw),
    started(started),
    number_(number),
    view_(startView)
{
    connect(tw, &Structure::selectionChanged, this, &structureView::changed);
    connect(tw, &Structure::changedScale, this, &structureView::changed);
    connect(started, &startedObject::erased, this, &structureView::startTool);
    connect(vS, &viewPortSettings::currentActionChanged, this, &structureView::startTool);
    connect(vS, &viewPortSettings::clipBoardActionChanged, this, &structureView::startTool);
    connect(vS, &viewPortSettings::settingschanged, this, &structureView::changed);
    connect(&appearance::instance(), &appearance::changed, this, &structureView::renewCursor);
    connect(&appearance::instance(), &appearance::changed, this, &structureView::changed);
    connect(this, &structureView::changed, this, &structureView::findPointed);
    renewCursor();
}

QList<shape> structureView::shapes()
{
    emit seen();
    const QTransform t = globalMatrix();
    const QList<shape> all = drawStructure({*tw, t, size_, shownElements(), tw->activeResults().contains(highlighted) ? highlighted : nullptr}, calculated);
    if(!hasMouse())
        return all;
    const QPointF at = marks().to;
    if(const Structure *p = pasted())
        return all + drawStructure({*p, QTransform(t.m11(), 0, 0, t.m22(), at.x(), at.y()), size_, Colin::beam | Colin::numbers | Colin::nload | Colin::support | Colin::joint});
    if(const std::optional<Load> load = loadTo(at))
        return all + drawLoad({*tw, t, size_}, *load);
    return all;
}

drawingGrid structureView::grid() const
{
    const QTransform t = globalMatrix();
    return {QPointF(t.dx(), t.dy()), t.m11(), drawing::cell(t.m11()), vS->color(Colin::C_Background), vS->color(Colin::C_Grid), vS->ink()};
}

Colin::Elements structureView::shownElements() const
{
    Colin::Elements elements = vS->elements(number_);
    if(calculated.stiffness)
        elements.setFlag(Colin::u, false); // only one deformed shape
    return elements;
}

// What the active tool finds at the mouse, or where it draws
catcher::Catch structureView::catchFor(const QPointF &mouse) const
{
    const Colin::Action toDraw = vS->toDraw();
    const Colin::clipboardAction toClip = vS->toClip();
    catcher::CatchCases cC = catcher::instance().CasesForAction(toDraw);
    bool always = toDraw != Colin::DrawNode && toDraw != Colin::DrawBeam && !started->isStarted(); // the others need an object
    if(toClip == Colin::pasteLoadRequestBeam || toClip == Colin::pasteLoadRequestNode)
    {
        cC = toClip == Colin::pasteLoadRequestBeam ? catcher::CatchedBeam : catcher::CatchedNode;
        always = true;
    }
    else if(toClip != Colin::noRequest)
    {
        cC = catcher::CatchedNode | catcher::CatchedGrid;
        always = false;
    }
    else if(toDraw == Colin::DrawMove && moveSnap() != catcher::CatchedNothing)
    {
        cC = moveSnap();
        always = false;
    }
    else if(drawsLoad())
        cC = drawnLoadSnap();
    return catchAt(mouse, visibleOnly(cC), always);
}

diagramPlace structureView::diagramAt(const QPointF &mouse) const
{
    if(!canDrag() || catchFor(mouse).what != catcher::CatchedNothing)
        return {};
    return nearestDiagram({*tw, globalMatrix(), size_, shownElements()}, mouse, catcher::instance().catchRange());
}

void structureView::findPointed()
{
    const bool isUseful = tw->activeResults().size() > 1; // nothing gets pale with a single one
    const Result *r = hasMouse() && isUseful ? diagramAt(mouse()).result : nullptr;
    if(r == pointed_)
        return;
    pointed_ = r;
    emit pointedChanged();
}

void structureView::mouseMoved()
{
    if(vS->toClip() == Colin::pasteRequest || drawsLoad())
    {
        emit changed(); // it is drawn at the mouse
        return;
    }
    findPointed();
    emit mouseChanged();
}

objectTip structureView::tip()
{
    if(!hasMouse())
        return {};
    const catcher::Catch found = catchFor(mouse());
    const QPointF pos = globalMatrix().inverted().map(found.at);
    const QString coordinates = unitSettings::instance().text(pos.x()) + ", " + unitSettings::instance().text(pos.y());
    switch(vS->toClip())
    {
    case Colin::noRequest:
        break;
    case Colin::copybasePointRequest:
        return {"copy", coordinates, tr("click on the base point to copy the selection")};
    case Colin::cutbasePointRequest:
        return {"cut", coordinates, tr("click on the base point to cut the selection")};
    case Colin::pasteRequest:
        return {"paste", coordinates, tr("click where the base point should be")};
    default:
        return {"paste", coordinates, tr("click on the node or beam that gets the load")};
    }

    const Colin::Action toDraw = vS->toDraw();
    if(drawsLoad() && found.what == catcher::CatchedNothing)
        return {colinIcons::icon(toDraw), loadText(drawnLoad(pos)), {}};
    if(toDraw == Colin::DrawMove && started->dragged() == startedObject::LoadValue && found.what != catcher::CatchedOrthoLokal)
    {
        Load l = tw->load(started->load());
        l.setP((started->start() - pos) / catcher::loadScale(*tw, *started, vS->toDraw()));
        return {colinIcons::icon(l.typ()), loadText(l), {}};
    }

    const QString number = QString::number(found.object);
    objectTip t = {found.what == catcher::CatchedNothing ? QString() : colinIcons::icon(found.what), coordinates, {}};
    switch(found.what)
    {
    case catcher::CatchedNode:
        t.text = tr("node #") + number;
        t.hint = tr("drag to move the node");
        break;
    case catcher::CatchedBeam:
    case catcher::CatchedMiddle:
        t.text = tr("beam #") + number;
        break;
    case catcher::CatchedCrossing:
        t.text = tr("beam #") + number + "\n" + tr("beam #") + QString::number(found.secondBeam);
        break;
    case catcher::CatchedLoadHotSpot:
    case catcher::CatchedLoad:
        t.icon = colinIcons::icon(tw->load(found.object).typ());
        t.text = tr("load #") + number;
        t.hint = found.what == catcher::CatchedLoad ? tr("drag to move the load") : tr("drag to change the load");
        break;
    case catcher::CatchedTemp:
        t.text = tr("temperature #") + number;
        t.hint = tr("drag to move the temperature");
        break;
    case catcher::CatchedOrthoGlob:
    case catcher::CatchedOrthoLokal:
        t.text = tr("orthogonal: ");
        if(toDraw == Colin::DrawBeam)
            t.text += Unit{"m"}.text(QLineF(tw->node(started->node()).toQPointF(), pos).length());
        else
        {
            const loadValue v(toDraw == Colin::DrawMove ? tw->load(started->load()) : drawnLoad(pos), Load::X);
            t.text += v.unit.text(QLineF(started->start(), pos).length() / fabs(catcher::loadScale(*tw, *started, vS->toDraw())));
        }
        break;
    case catcher::CatchedBeamEnd:
        t.icon = colinIcons::icon(toDraw);
        t.text = tr("%1 at the %2 end of beam #%3")
                     .arg((toDraw & Colin::DrawJoint) == Colin::DrawJoint ? tr("add hinge") : tr("add double force or moment"),
                          found.isRight ? tr("right") : tr("left"),
                          number);
        break;
    case catcher::CatchedGrid:
        if(drawsLoad())
            t.text = loadText(drawnLoad(pos));
        break;
    default:
        if(const diagramPlace line = diagramAt(mouse()); line.result)
            return {colinIcons::icon(catcher::CatchedBeam), tr("beam #%1").arg(line.beam), {}};
        break;
    }
    if(!canDrag())
        t.hint.clear();
    return t;
}

// of the node or the beam, or only of the combination with its line there
QPixmap structureView::resultsAtMouse(const double &pixelRatio) const
{
    const QList<const Result *> results = tw->activeResults();
    if(!hasMouse() || !canDrag() || results.isEmpty())
        return {};
    const catcher::Catch found = catchFor(mouse());
    if(found.what == catcher::CatchedNode)
        return nodeResults(pixelRatio, tw, found.object);
    if(found.what == catcher::CatchedBeam || found.what == catcher::CatchedMiddle)
        return beamResults(pixelRatio, tw, results, found.object, tw->beam(found.object).transform().inverted().map(globalMatrix().inverted().map(found.at)).x());
    const diagramPlace line = diagramAt(mouse());
    return line.result ? beamResults(pixelRatio, tw, {line.result}, line.beam, line.x) : QPixmap();
}

mouseMarks structureView::marks()
{
    if(!hasMouse())
        return {};
    const catcher::Catch found = catchFor(mouse());
    const Colin::Action toDraw = vS->toDraw();
    mouseMarks m;
    m.to = found.at;
    if(vS->toClip() == Colin::noRequest && toDraw == Colin::DrawBeam && started->node() > -1)
    {
        m.isLine = true;
        m.from = globalMatrix().map(tw->node(started->node()).toQPointF());
    }
    if((toDraw == Colin::DrawSelect || toDraw == Colin::DrawZoomRect) && lastMouseButtons == Qt::LeftButton)
    {
        m.isFrame = true;
        m.from = lastMousePosition;
        m.to = mouse();
    }
    if(toDraw == Colin::DrawBeam || toDraw == Colin::DrawNode)
    {
        QPointF pos = globalMatrix().inverted().map(found.at);
        if(found.what == catcher::CatchedGrid)
            fuzzyNull(&pos); // 0.00 instead of x.xxe-10
        const unitSettings &units = unitSettings::instance();
        m.x = units.shortText(pos.x()) + " m";
        m.y = units.shortText(pos.y()) + " m";
    }
    return m;
}

const Structure *structureView::pasted() const
{
    if(vS->toClip() != Colin::pasteRequest)
        return nullptr;
    Structure *toPaste = clipboard::toPaste();
    toPaste->setScaleM(tw->scaleM());
    toPaste->setScaleP(tw->scaleP());
    toPaste->setScaleU(tw->scaleU());
    toPaste->setScaleLineLoad(tw->scaleLineLoad());
    return toPaste;
}

std::optional<Load> structureView::loadTo(const QPointF &mouse) const
{
    if(vS->toClip() != Colin::noRequest || !drawsLoad())
        return {};
    Load l = drawnLoad(globalMatrix().inverted().map(mouse));
    if(l.isDistributed())
        l.setShape(l.outline(tw->beam(l.at()).toQLineF(), tw->scaleLineLoad()));
    return l;
}

// The load that is drawn with the mouse, from the last click to pos
Load structureView::drawnLoad(const QPointF &pos) const
{
    QPointF d = started->start() - pos;
    fuzzyNull(&d);
    // the arc is as long as the way of the mouse, a rotation ends when it is full
    const bool isRotation = vS->toDraw() == Colin::DrawRotation;
    const double zoom = globalMatrix().m11();
    double length = QLineF(QPointF(), d).length() * zoom;
    if(isRotation)
        length = qMin(length, qDegreesToRadians(fullArc) * momentRadius);
    const double M = (d.x() > 0 ? 1 : -1) * length / catcher::arcScale(*tw, isRotation, zoom);

    Load l;
    l.setSet(tw->currentLoadSet());
    l.setBeam(started->beam());
    l.setP(d / catcher::loadScale(*tw, *started, vS->toDraw()));
    switch(vS->toDraw())
    {
    case Colin::DrawNLoad:
        l.setTyp(Load::nodeLoad);
        l.setBeam(started->node());
        break;
    case Colin::DrawMoment:
        l.setTyp(Load::moment);
        l.setBeam(started->node());
        l.setP(QPointF());
        l.setM(M);
        break;
    case Colin::DrawDisplacement:
        l.setTyp(Load::forcedDisplacement);
        l.setBeam(started->node());
        break;
    case Colin::DrawRotation:
        l.setTyp(Load::forcedRotation);
        l.setBeam(started->node());
        l.setP(QPointF());
        l.setM(M);
        break;
    case Colin::DrawILoad:
        l.setTyp(Load::increasingLinearLoad);
        break;
    case Colin::DrawDLoad:
        l.setTyp(Load::decreasingLinearLoad);
        break;
    case Colin::DrawDoubleLoad:
    case Colin::DrawDoubleMoment:
    {
        const Beam &b = tw->beam(started->beam());
        const bool left = b.leftNodeI() == started->node();
        if(vS->toDraw() == Colin::DrawDoubleMoment)
        {
            l.setTyp(left ? Load::doubleMomentLeft : Load::doubleMomentRight);
            l.setP(QPointF());
            l.setM(M);
            break;
        }
        l.setTyp(left ? Load::doubleLoadLeft : Load::doubleLoadRight);
        QPointF p = b.transform().inverted().map(pos) - QPointF(left ? 0 : b.l(), 0); // along and across the beam
        fuzzyNull(&p);
        l.setP(p / tw->scaleP());
        break;
    }
    default:
        l.setTyp(Load::uniformlyDistibutedLoad);
    }
    return l;
}

// The second click of a load only gives its size and direction
catcher::CatchCases structureView::drawnLoadSnap() const
{
    return catcher::instance().CasesForAction(vS->toDraw()) &
           ~(catcher::CatchedNode | catcher::CatchedBeam | catcher::CatchedMiddle | catcher::CatchedBeamEnd);
}

void structureView::addDrawnLoad(const QPointF &p)
{
    const QPointF end = catchAt(p, drawnLoadSnap()).at;
    const Load l = drawnLoad(globalMatrix().inverted().map(end));
    tw->beginScript(tr("add load"));
    tw->addLoad(l);
    tw->prepareFor(l);
    tw->endScript();
    started->finish();
}

void structureView::zoomClick(const QPointF &p)
{
    const double factor = 2 * zoomfactor;
    zoomAt(p, vS->toDraw() == Colin::DrawZoomIn ? factor : 1 / factor);
}

// Touchpads send parts of a notch of the wheel (120), and 0 while they scroll horizontally
static double wheelFactor(int angleDelta)
{
    const double steps = angleDelta / (15. * 8);
    if(qAbs(steps) < 1.)
        return pow(zoomfactor, steps);
    if(steps > 0)
        return zoomfactor * steps;
    return -1.0 / (zoomfactor * steps);
}

void structureView::wheel(const QWheelEvent *e)
{
    const double factor = wheelFactor(e->angleDelta().y());

    const Colin::Elements scaled = vS->wheelMod(e->modifiers());
    if(!scaled)
        zoomAt(e->position(), factor);
    if(scaled.testFlag(Colin::u))
        tw->setScaleU(factor * tw->scaleU());
    if(scaled.testFlag(Colin::N)) // all loads together, their ratio is set in the scalePanel
    {
        tw->setScaleP(factor * tw->scaleP());
        tw->setScaleLineLoad(factor * tw->scaleLineLoad());
    }
    if(scaled.testFlag(Colin::M))
        tw->setScaleM(factor * tw->scaleM());
}

// the point p of the viewport stays where it is
void structureView::zoomAt(const QPointF &p, const double &factor)
{
    if((globalMatrix().m11() < minZoomfactor && factor < 1) ||
       (globalMatrix().m11() > maxZoomfactor && factor > 1))
        return;

    setGlobalMatrix(globalMatrix() * QTransform(factor, 0, 0, factor,
                                                p.x() * (1 - factor), p.y() * (1 - factor)));
}

void structureView::setSize(const QSize &s)
{
    size_ = s;
    emit changed();
    emit resized();
}

QTransform structureView::viewToPixels() const
{
    return QTransform(sizeUnit(), 0, 0, sizeUnit(), size_.width() / 2., size_.height() / 2.);
}

void structureView::setView(const QTransform &v)
{
    // a zoom of 0, inf or nan can never be undone by zooming, start over
    const bool isValid = v.m11() > 0 && qIsFinite(v.m11()) && qIsFinite(v.dx()) && qIsFinite(v.dy());
    view_ = isValid ? v : startView;
}

void structureView::setGlobalMatrix(const QTransform &m)
{
    setView(m * viewToPixels().inverted());
    emit viewMoved();
}

// for copy and paste: a node, a point of the grid or just where the mouse is
QPointF structureView::basePointAt(QPointF p) const
{
    const catcher::Catch found = catchAt(p, catcher::CatchedNode | catcher::CatchedGrid);
    if(found.what == catcher::CatchedNode)
        return tw->node(found.object).toQPointF();
    p = globalMatrix().inverted().map(found.at);
    if(found.what == catcher::CatchedGrid)
    {
        // without the rounding errors of the view
        if(qFuzzyCompare(p.x(), int(p.x())))
            p.setX(int(p.x()));
        if(qFuzzyCompare(p.y(), int(p.y())))
            p.setY(int(p.y()));
    }
    return p;
}

// The base point of what is copied or pasted, or the object that gets the load
void structureView::clickClipboard(const QPointF &p)
{
    const Colin::clipboardAction action = vS->toClip();
    if(action == Colin::copybasePointRequest || action == Colin::cutbasePointRequest)
    {
        clipboard::copy(*tw, basePointAt(p));
        if(action == Colin::cutbasePointRequest)
            tw->deleteSelection();
        vS->setClipBoard(Colin::noRequest);
        return;
    }
    if(action == Colin::pasteRequest)
        tw->mergeWith(clipboard::toPaste(), basePointAt(p));
    else
    {
        const catcher::Catch found = catchFor(p);
        if(found.what == catcher::CatchedNothing)
            return;
        pasteLoad(found.object);
    }
    clipboard::clear();
}

void structureView::pasteLoad(int nodeOrBeam)
{
    tw->beginScript(tr("paste"));
    Load l = clipboard::toPaste()->load(0);
    l.setBeam(nodeOrBeam);
    if(l.set() >= 0)
    {
        // the load set with the same name, a new one if there is none
        const LoadSet &b = clipboard::toPaste()->loadSet(l.set());
        int set = tw->getLoadSetIDbyName(b.name());
        if(set == -1)
            set = tw->addLoadSet(b);
        l.setSet(set);
    }
    tw->addLoad(l);
    tw->prepareFor(l);
    tw->endScript();
}

void structureView::press(const QMouseEvent *e)
{
    const QPointF p = e->position();
    if(vS->toClip() != Colin::noRequest)
    {
        if(e->button() == Qt::LeftButton)
            clickClipboard(p);
        else
            clipboard::clear(); // like Esc
        return;
    }
    if(e->button() != Qt::LeftButton && e->button() != Qt::RightButton)
        return;

    if(lastMouseButtons == Qt::LeftButton && vS->toDraw() == Colin::DrawMove)
        endMove(); // another button is pressed while dragging

    lastMousePosition = e->pos();
    lastMouseButtons = e->button();
    if(e->deviceType() == QInputDevice::DeviceType::TouchScreen &&
       (vS->toDraw() == Colin::DrawMove || vS->toDraw() == Colin::DrawSelect)) // the others draw at once
        hold.start(QGuiApplication::styleHints()->mousePressAndHoldInterval(), this);

    // right click: open the menus
    if(e->buttons().testFlag(Qt::RightButton))
    {
        openMenu(p);
        return;
    }

    // left click: draw and move objects

    if((vS->toDraw() & Colin::DrawSupport) == Colin::DrawSupport)
    {
        addSupport(p);
        return;
    }
    switch(vS->toDraw())
    {
    case Colin::DrawMove:
        setCursor(Qt::ClosedHandCursor);
        findMoveObject(p);
        return;
    case Colin::DrawDoubleLoad:
    case Colin::DrawDoubleMoment:
        addDoubleLoad(p);
        return;
    case Colin::DrawNode:
        addNode(p);
        return;
    case Colin::DrawBeam:
        addBeam(p);
        return;
    case Colin::DrawNLoad:
    case Colin::DrawMoment:
    case Colin::DrawDisplacement:
    case Colin::DrawRotation:
        addNLoad(p);
        return;
    case Colin::DrawILoad:
    case Colin::DrawULoad:
    case Colin::DrawDLoad:
        addSLoad(p);
        return;
    case Colin::DrawTemp:
        addTemp(p);
        return;
    case Colin::DrawZoomIn:
    case Colin::DrawZoomOut:
        zoomClick(p);
        return;
    case Colin::DrawJointN:
    case Colin::DrawJointQ:
    case Colin::DrawJointM:
        addJoint(p);
        return;
    default:
        return;
    }
}

// a finger that does not move is the right mouse button
void structureView::timerEvent(QTimerEvent *)
{
    hold.stop();
    lastMouseButtons = Qt::NoButton;
    if(vS->toDraw() == Colin::DrawMove)
        endMove();
    openMenu(lastMousePosition);
}

void structureView::openMenu(const QPointF &at)
{
    const catcher::Catch found = catchAt(at, visibleOnly(catcher::CatchStdSelect), true);
    const structureModel::list list = found.what == catcher::CatchedNode      ? structureModel::Nodes
                                      : found.what == catcher::CatchedBeam    ? structureModel::Beams
                                      : found.what == catcher::CatchedNothing ? structureModel::Nothing
                                                                              : structureModel::Forces;
    emit menuWanted({list, found.object, -1}, at);
}

void structureView::endMove()
{
    started->finish();
    setCursor(Qt::OpenHandCursor);
}

void structureView::release(const QMouseEvent *e)
{
    hold.stop();
    const bool wasPressed = lastMouseButtons == Qt::LeftButton; // not by the click that pastes or sets a base point
    lastMouseButtons = Qt::NoButton;
    if(!wasPressed)
        return;

    const QRect r = QRect(lastMousePosition, e->pos()).normalized();
    const bool isClick = (e->pos() - lastMousePosition).manhattanLength() < QGuiApplication::styleHints()->startDragDistance();
    switch(vS->toDraw())
    {
    case Colin::DrawMove:
        endMove();
        return;
    case Colin::DrawSelect:
        if(isClick)
            selectNearest(e->position());
        else
            selectRect(r);
        return;
    case Colin::DrawZoomRect:
        if(!isClick)
            zoomRect(globalMatrix().inverted().mapRect(QRectF(r)), size_);
        return;
    default:
        return;
    }
}

void structureView::drag(const QMouseEvent *e)
{
    if(hold.isActive())
    {
        if((e->pos() - lastMousePosition).manhattanLength() < QGuiApplication::styleHints()->startDragDistance())
            return;
        hold.stop();
    }
    if(lastMouseButtons == Qt::LeftButton && vS->toDraw() == Colin::DrawMove)
    {
        const bool movesToObject = started->dragged() == startedObject::LoadPlace;
        const catcher::Catch found = catchAt(e->position(), moveSnap(), movesToObject);
        QPointF p = globalMatrix().inverted().map(found.at);
        switch(started->dragged())
        {
        case startedObject::Nothing:
            translate(e->pos() - lastMousePosition);
            break;
        case startedObject::NodePlace:
            fuzzyNull(&p);
            tw->beginMove();
            tw->moveNode(started->node(), p);
            break;
        case startedObject::LoadPlace:
            if(found.what != catcher::CatchedNothing && tw->load(started->load()).at() != found.object)
            {
                tw->beginMove();
                tw->setPos(started->load(), found.object);
            }
            break;
        case startedObject::LoadValue:
        {
            Load l = tw->load(started->load());
            l.setP((started->start() - p) / catcher::loadScale(*tw, *started, vS->toDraw()));
            tw->beginMove();
            tw->editLoad(started->load(), l);
            break;
        }
        case startedObject::Fixed:
            break;
        }
        lastMousePosition = e->pos();
    }
}

void structureView::translate(const QPoint &p)
{
    setGlobalMatrix(globalMatrix() * QTransform::fromTranslate(p.x(), p.y()));
}

void structureView::startTool()
{
    lastMouseButtons = Qt::NoButton;
    renewCursor();
    emit changed();
}

void structureView::renewCursor()
{
    setCursor(vS->toClip() == Colin::noRequest ? toolCursor(vS->toDraw()) : QCursor(Qt::CrossCursor));
}

// without the loads if this viewport does not show them
catcher::CatchCases structureView::visibleOnly(const catcher::CatchCases &c) const
{
    if(vS->elements(number_).testFlag(Colin::nload))
        return c;
    return c & ~(catcher::CatchedLoad | catcher::CatchedLoadHotSpot | catcher::CatchedTemp);
}

// What the moved object snaps to, nothing if the view is moved
catcher::CatchCases structureView::moveSnap() const
{
    switch(started->dragged())
    {
    case startedObject::NodePlace:
        return catcher::CatchedGrid;
    case startedObject::LoadPlace:
        return tw->load(started->load()).isOnBeam() ? catcher::CatchedBeam : catcher::CatchedNode;
    case startedObject::LoadValue:
        if(tw->load(started->load()).isDistributed())
            return catcher::CatchedOrthoGlob | catcher::CatchedOrthoLokal | catcher::CatchedGrid;
        return catcher::CatchedOrthoGlob | catcher::CatchedGrid;
    default:
        return catcher::CatchedNothing;
    }
}

void structureView::findMoveObject(const QPointF &p)
{
    const catcher::Catch found = catchAt(p, visibleOnly(catcher::CatchStdMove), true);
    QString icon;
    switch(found.what)
    {
    case catcher::CatchedNode:
        started->hold(startedObject::NodePlace, found.object);
        icon = colinIcons::icon(Colin::DrawNode);
        break;
    case catcher::CatchedLoad:
    case catcher::CatchedTemp:
        started->hold(startedObject::LoadPlace, found.object);
        icon = colinIcons::icon(tw->load(found.object).typ());
        break;
    case catcher::CatchedLoadHotSpot:
    {
        const Load &l = tw->load(found.object);
        started->hold(startedObject::LoadValue, found.object);
        // where the load touches the beam or node
        started->setStart(l.hotSpot() + QPointF(l.Px(), l.Pz()) * catcher::loadScale(*tw, *started, vS->toDraw()));
        icon = colinIcons::icon(l.typ());
        break;
    }
    case catcher::CatchedBeam:
        started->hold(startedObject::Fixed, found.object);
        break;
    default:
        break;
    }
    if(found.what != catcher::CatchedNothing)
        setCursor(dragCursor(icon));
}

// the node that was found, or a new one at this place
int structureView::nodeAt(const catcher::Catch &found)
{
    QPointF pos = globalMatrix().inverted().map(found.at);
    switch(found.what)
    {
    case catcher::CatchedNode:
        return found.object;
    case catcher::CatchedBeam:
    case catcher::CatchedMiddle:
        return tw->splitBeams({found.object}, pos);
    case catcher::CatchedCrossing:
        return tw->splitBeams({found.object, found.secondBeam}, pos);
    case catcher::CatchedGrid:
        fuzzyNull(&pos);
        break;
    default:
        break;
    }
    return tw->addNode(Node(pos.x(), pos.y()));
}

void structureView::addNode(const QPointF &p)
{
    nodeAt(catchAt(p, catcher::CatchStdNode));
}

void structureView::addBeam(const QPointF &p)
{
    const catcher::Catch found = catchAt(p, catcher::CatchStdBeam);
    const int first = started->node();
    if(first == -1)
    {
        started->startAtNode(nodeAt(found));
        return;
    }
    if(found.what == catcher::CatchedNode && found.object == first)
        return;

    tw->beginScript(tr("add beam"));
    const int second = nodeAt(found);
    tw->addBeam(Beam(tw, first, second, LIB.currentMaterial(), LIB.currentCrossSection()));
    tw->endScript();
    started->startAtNode(second);
}

void structureView::addSupport(const QPointF &p)
{
    const catcher::Catch found = catchAt(p, catcher::CatchStdSupport, true);
    if(found.what == catcher::CatchedNode)
        tw->setSupport(found.object, Support(vS->toDraw()));
}

void structureView::addNLoad(const QPointF &p)
{
    if(started->node() < 0)
    {
        const catcher::Catch found = catchAt(p, catcher::CatchStdLoad, true);
        if(found.what == catcher::CatchedNode || found.what == catcher::CatchedBeam || found.what == catcher::CatchedMiddle)
        {
            started->startAtNode(nodeAt(found));
        }
    }
    else
        addDrawnLoad(p);
}

void structureView::addSLoad(const QPointF &p)
{
    if(started->beam() < 0)
    {
        const catcher::Catch found = catchAt(p, catcher::CatchedBeam, true);
        if(found.what == catcher::CatchedBeam)
            started->startAtBeam(found.object, globalMatrix().inverted().map(found.at));
    }
    else
        addDrawnLoad(p);
}

void structureView::addTemp(const QPointF &p)
{
    addTemperature(); // of the beam before
    const catcher::Catch found = catchAt(p, catcher::CatchStdSLoad, true);
    if(found.what == catcher::CatchedBeam)
        started->heat(found.object, number_);
    emit temperatureChanged();
    emit changed();
}

QPointF structureView::heatedPlace() const
{
    return asksTemperature() ? globalMatrix().map(tw->beam(started->beam()).middleP()) : QPointF();
}

void structureView::setTemperature(double value)
{
    started->temperature.value = value;
    emit temperatureChanged();
}

void structureView::setDifference(bool on)
{
    started->temperature.isDifference = on;
    emit temperatureChanged();
}

void structureView::addTemperature()
{
    const startedObject::thermometer chosen = started->temperature;
    const int beam = started->beam();
    if(beam < 0)
        return;
    started->finish();
    if(chosen.isDifference)
        tw->addLoad(Load(Load::tempDiffrence, beam, 0, chosen.value, 0, tw->currentLoadSet()));
    else
        tw->addLoad(Load(Load::tempChange, beam, chosen.value, 0, 0, tw->currentLoadSet()));
}

void structureView::addJoint(const QPointF &p)
{
    int joint = Beam::Nl;
    if(vS->toDraw() == Colin::DrawJointQ)
        joint = Beam::Ql;
    if(vS->toDraw() == Colin::DrawJointM)
        joint = Beam::Ml;

    const catcher::Catch found = catchAt(p, catcher::CatchStdJoint, true);
    if(found.what == catcher::CatchedBeamEnd)
    {
        tw->setJoint(found.object, joint + (found.isRight ? 3 : 0), true);
    }
    else if(found.what == catcher::CatchedMiddle || found.what == catcher::CatchedBeam)
    {
        tw->beginScript(tr("add hinge"));
        nodeAt(found);
        tw->setJoint(tw->beam_n() - 1, joint, true); // the new beam starts at the new node
        tw->endScript();
    }
}

void structureView::addDoubleLoad(const QPointF &p)
{
    if(started->beam() < 0)
    {
        const catcher::Catch found = catchAt(p, catcher::CatchStdDLoad, true);
        if(found.what == catcher::CatchedBeamEnd)
        {
            started->startAtBeamEnd(found.object, found.isRight);
        }
    }
    else
        addDrawnLoad(p);
}

// Ctrl or Shift: objects are added to the selection
static bool keepsSelection()
{
    return QGuiApplication::keyboardModifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
}

void structureView::selectNearest(const QPointF &p)
{
    const catcher::Catch found = catchAt(p, visibleOnly(catcher::CatchStdSelect), true);
    if(!keepsSelection())
    {
        tw->deselectAll();
    }
    switch(found.what)
    {
    case catcher::CatchedNode:
        tw->selectNode(found.object, true);
        if(tw->node(found.object).hasSupport())
            tw->selectSupport(found.object, true);
        break;
    case catcher::CatchedBeam:
        tw->selectBeam(found.object, true);
        break;
    case catcher::CatchedLoad:
    case catcher::CatchedTemp:
        tw->selectLoad(found.object, true);
        break;
    default:
        break;
    }
}

void structureView::selectRect(const QRect &r)
{
    tw->selectRect(globalMatrix().inverted().mapRect(QRectF(r)), keepsSelection(), vS->elements(number_).testFlag(Colin::nload));
}

void structureView::zoomRect(const QRectF &r, const QSizeF &size, bool keepSpace)
{
    // the symbols of supports, moments and temperatures are up to 100 pixels large
    const double margin = keepSpace ? qMin(100., qMin(size.width(), size.height()) / 4) : 0;
    double zoom = qMin((size.width() - 2 * margin) / r.width(),
                       (size.height() - 2 * margin) / r.height());
    if(!(zoom > minZoomfactor && zoom < maxZoomfactor)) // e.g. a single node has no size
        zoom = globalMatrix().m11();
    const QPointF dP = QRectF(rect()).center() - r.center() * zoom;
    setGlobalMatrix(QTransform(zoom, 0, 0, zoom, dP.x(), dP.y()));
}
