// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include <QElapsedTimer>
#include <QStyleHints>
#include "viewport.h"

#include "drawing.h"
#include "loadvalue.h"
#include "objectmenu.h"
#include "opencell.h"
#include "resultpixmap.h"
#include "selectorbox.h"
#include "unitsettings.h"

catcher::CatchCases viewport::movingObject = catcher::CatchedNothing;

Structure *viewport::toPaste_ = 0;

const double zoomfactor = 1.2;
const double maxZoomfactor = 100000.0;
const double minZoomfactor = 0.1;

const QTransform startView(0.08, 0, 0, 0.08, -0.3, -0.3); // the origin is in the upper left

const int edge = 10; // the space around the controls, as for the scale of the grid

viewport::viewport(Structure *tw, int id, QWidget *parent) :
    QWidget(parent),
    tw(tw),
    id_(id),
    view_(startView)
{
    mouseIsOverChild = false;
    linker = new selectorButton(svgIcons::svgIcon("link"), this);
    linker->setCheckable(true);
    linker->setChecked(isLinked());
    maximizer = new selectorButton(svgIcons::svgIcon("window"), this);
    hider = new selectorButton(svgIcons::svgIcon("close"), this);
    allshower = new selectorButton(svgIcons::svgIcon("windows"), this);

    // in the top right corner
    const int margin = edge - selectorBox::offset / 2;
    QHBoxLayout *buttons = new QHBoxLayout(this);
    buttons->setContentsMargins(0, margin, margin, 0);
    buttons->setSpacing(0);
    buttons->addStretch();
    for(selectorButton *b : {linker, maximizer, hider, allshower})
        buttons->addWidget(b, 0, Qt::AlignTop);

    setAttribute(Qt::WA_OpaquePaintEvent); // the grid fills everything
    setMouseTracking(true);
    lastMouseButtons = Qt::NoButton;
    lastMousePosition = QPoint(-100, 100);

    selec = new drawSelectionWidget(id, this);
    combinations = new combinationSelector(tw, this);
    connect(combinations, &combinationSelector::resized, this, &viewport::placeSelectors);
    placeSelectors();

    setCursor(Qt::OpenHandCursor);
    selec->setCursor(Qt::ArrowCursor);
    combinations->setCursor(Qt::ArrowCursor);

    tooltip = new viewPortToolTip(this);

    installEventFilter(tooltip);
    linker->installEventFilter(tooltip);
    maximizer->installEventFilter(tooltip);
    hider->installEventFilter(tooltip);
    allshower->installEventFilter(tooltip);
    selec->installEventFilter(tooltip);
    combinations->installEventFilter(tooltip);

    connect(tw, &Structure::selectionChanged, this, qOverload<>(&viewport::update));
    connect(tw, &Structure::erasedNode, this, &viewport::endMoveOfErased);
    connect(tw, &Structure::erasedLoad, this, &viewport::endMoveOfErased);
    connect(tw, &Structure::changedScale, this, qOverload<>(&viewport::update));

    connect(linker, &selectorButton::clicked, this, [this](bool on)
            { vS->setLinked(id_, on); });

    connect(vS, &viewPortSettings::linkedChanged, this, [this]()
            { linker->setChecked(isLinked()); });

    connect(maximizer, &selectorButton::clicked, this, &viewport::maximizeMe);
    connect(hider, &selectorButton::clicked, this, &viewport::hideMe);
    connect(allshower, &selectorButton::clicked, this, &viewport::showAll);
    connect(&viewPortSettings::instance(), &viewPortSettings::currentActionChanged, this, &viewport::setDrawCursor);
    connect(&viewPortSettings::instance(), &viewPortSettings::clipBoardActionChanged, this, &viewport::setClipCursor);
    connect(&appearance::instance(), &appearance::changed, this, &viewport::renewCursor);

    allshower->hide();
}

void viewport::setFullyArea(bool doI)
{
    linker->setHidden(doI);
    maximizer->setHidden(doI);
    hider->setHidden(doI);
    allshower->setHidden(!doI);
}

// an arrow around the origin
static void drawRotation(QPainter *p, const QTransform &t)
{
    const QColor color = drawing::axisColor(2);
    p->save();
    p->translate(t.dx(), t.dy());
    p->setPen(color);
    p->setBrush(color);
    p->drawArc(-30, -30, 60, 60, -45 * 16, 90 * 16);
    p->drawPolygon(QTransform().rotate(-45).map(QPolygon({QPoint(27, 0), QPoint(33, 0), QPoint(30, -8)})));
    p->restore();
}

void viewport::paintEvent(QPaintEvent *)
{
#ifndef QT_NO_DEBUG
    QElapsedTimer t;
    t.start();
#endif // QT_NO_DEBUG

    QPainter p(this);

    // a zoom of 0, inf or nan can never be undone by zooming, start over
    if(!(view_.m11() > 0) || !qIsFinite(view_.m11()) ||
       !qIsFinite(view_.dx()) || !qIsFinite(view_.dy()))
        view_ = startView;
    const QTransform globM = globalMatrix();

    // background and grid, its lines are sharp without antialiasing

    drawing::drawGrid(&p, globM, rect(), vS->color(Colin::C_Background), vS->color(Colin::C_Grid));

    // coordinate system in the origin

    p.setRenderHint(QPainter::Antialiasing, vS->antialiasing());
    drawing::drawAxes(&p, globM, false);
    drawRotation(&p, globM);

    // scale of the grid

    drawing::drawScale(&p, globM.m11(), vS->ink());

    // draw the structure
    drawStruct(&p);

    if(isTopLeft())
    {
        const QRect results = selec->geometry(), views = allshower->geometry();
        const bool isEmpty = tw->node_n() == 0;
        p.setPen(vS->ink());
        if(isEmpty)
            p.drawText(rect().adjusted(0, 2 * edge + hider->sizeHint().height(), -edge, 0), // below the buttons
                       Qt::AlignRight, tr("Draw a beam to start,\nthen add supports and loads."));
        if(!isEmpty && !vS->foundResults)
            p.drawText(QRect(results.right() + edge, results.top(), width(), results.height()),
                       Qt::AlignVCenter, tr("← choose visible results"));
        if(!isEmpty && !vS->foundViews)
            p.drawText(QRect(0, views.top(), views.left() - edge, views.height()),
                       Qt::AlignRight | Qt::AlignVCenter, tr("split the view →"));
    }

    // cursor
    drawCursorAxes(&p);

    // frame
    p.setPen(Qt::darkGray); // seen on light and dark backgrounds
    p.setBrush(Qt::NoBrush);
    p.setRenderHint(QPainter::Antialiasing, false);
    p.drawRect(rect().adjusted(0, 0, -1, -1));

#ifndef QT_NO_DEBUG
    p.resetTransform();
    p.setPen(vS->ink());
    p.drawText(QRect(width() - 100, height() - 40, 100, 40),
               QString("drawing time = %1 ms")
                   .arg(t.elapsed()));
#endif // QT_NO_DEBUG
}

void viewport::drawStruct(QPainter *p)
{
    Colin::Elements elements = viewPortSettings::instance().elements(id());
    if(marks.stiffness)
        elements.setFlag(Colin::u, false); // only one deformed shape
    sPainter.drawStruct(*tw, p, globalMatrix(), elements);
    sPainter.drawMarks(*tw, marks);
}

static QString coordinates(const QPointF &p)
{
    return unitSettings::instance().text(p.x()) + ", " + unitSettings::instance().text(p.y());
}

void viewport::drawCursorAxes(QPainter *p)
{
    if(mouseIsOverChild)
        return;
    QPointF cursorpos = mapFromGlobal(QCursor::pos());

    if(cursorpos.x() < 0 || cursorpos.y() < 0 ||
       cursorpos.x() > width() - 1 || cursorpos.y() > height() - 1)
        return;

    if(childAt(cursorpos.toPoint())) // mouse is over a button or the selection widget
        return;

    const Colin::Action toDraw = vS->toDraw();
    const Colin::clipboardAction toClip = vS->toClip();
    const bool hasFirst = tw->lastObjectNode() > -1 || tw->lastObjectBeam() > -1; // of two clicks
    const bool drawsLoad = hasFirst && Colin::testForLoad(toDraw);

    // snap the cursor
    catcher::CatchCases cC = catcher::instance().CasesForAction(toDraw);
    bool always = toDraw != Colin::drawNode && toDraw != Colin::drawBeam && !hasFirst; // the others need an object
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
    else if(toDraw == Colin::drawMove && moveSnap() != catcher::CatchedNothing)
    {
        cC = moveSnap();
        always = false;
    }
    else if(drawsLoad)
        cC = drawnLoadSnap();
    cC = visibleOnly(cC);
    const catcher::Catch found = catcher::instance().catchAt(*tw, cursorpos, cC, globalMatrix(), always);
    cursorpos = found.at;
    QPointF globalpos = globalMatrix().inverted().map(cursorpos);

    // set the tooltip
    const colinIcons &icons = colinIcons::instance();
    QIcon icon = found.what == catcher::CatchedNothing ? QIcon() : icons.icon(found.what);
    QString text = coordinates(globalpos), hint;
    QPixmap results;
    const bool canDrag = toDraw == Colin::drawMove && movingObject == catcher::CatchedNothing;
    const bool hasResults = canDrag && !tw->activeResults().isEmpty();
    if(toClip == Colin::copybasePointRequest)
    {
        icon = svgIcons::svgIcon("copy");
        hint = tr("click on the base point to copy the selection");
    }
    else if(toClip == Colin::cutbasePointRequest)
    {
        icon = svgIcons::svgIcon("cut");
        hint = tr("click on the base point to cut the selection");
    }
    else if(toClip != Colin::noRequest)
    {
        icon = svgIcons::svgIcon("paste");
        hint = toClip == Colin::pasteRequest ? tr("click where the base point should be") : tr("click on the node or beam that gets the load");
    }
    else if(drawsLoad && found.what == catcher::CatchedNothing)
    {
        icon = icons.icon(toDraw);
        text = loadText(drawnLoad(globalpos));
    }
    else if(toDraw == Colin::drawMove && movingObject == catcher::CatchedLoadHotSpot && found.what != catcher::CatchedOrthoLokal)
    {
        Load l = tw->load(tw->lastObjectLoad());
        l.setP((tw->lastObjectClick() - globalpos) / catcher::instance().loadScale(*tw));
        icon = icons.icon(l.typ());
        text = loadText(l);
    }
    else
        switch(found.what)
        {
        case catcher::CatchedNode:
            text = tr("node #") + QString::number(found.object);
            hint = tr("drag to move the node");
            if(hasResults)
                results = nodeResults(this, tw, found.object);
            break;
        case catcher::CatchedBeam:
        case catcher::CatchedMiddle:
            text = tr("beam #") + QString::number(found.object);
            if(hasResults)
                results = beamResults(this, tw, found.object, tw->beam(found.object).transform().inverted().map(globalpos).x());
            break;
        case catcher::CatchedCrossing:
            text = tr("beam #") + QString::number(found.object) + "\n" + tr("beam #") + QString::number(found.secondBeam);
            break;
        case catcher::CatchedLoadHotSpot:
        case catcher::CatchedLoad:
            icon = icons.icon(tw->load(found.object).typ());
            text = tr("load #") + QString::number(found.object);
            hint = found.what == catcher::CatchedLoad ? tr("drag to move the load") : tr("drag to change the load");
            break;
        case catcher::CatchedTemp:
            text = tr("temperature #") + QString::number(found.object);
            hint = tr("drag to move the temperature");
            break;
        case catcher::CatchedOrthoGlob:
        case catcher::CatchedOrthoLokal:
            text = tr("orthogonal: ");
            if(toDraw == Colin::drawBeam)
                text += Unit{"m"}.text(QLineF(tw->node(tw->lastObjectNode()).toQPointF(), globalpos).length());
            else
            {
                const loadValue v(toDraw == Colin::drawMove ? tw->load(tw->lastObjectLoad()) : drawnLoad(globalpos), Load::X);
                text += v.unit.text(QLineF(tw->lastObjectClick(), globalpos).length() / fabs(catcher::instance().loadScale(*tw)));
            }
            break;
        case catcher::CatchedBeamEnd:
            icon = icons.icon(toDraw);
            text = tr("%1 at the %2 end of beam #%3")
                       .arg((toDraw & Colin::drawJoint) == Colin::drawJoint ? tr("add hinge") : tr("add double force or moment"),
                            found.isRight ? tr("right") : tr("left"),
                            QString::number(found.object));
            break;
        case catcher::CatchedGrid:
            if(drawsLoad)
                text = loadText(drawnLoad(globalpos));
            break;
        default:
            break;
        }
    if(toClip == Colin::noRequest && !canDrag)
        hint.clear();
    if(toClip == Colin::noRequest && toDraw == Colin::drawTemp && termoValueWidget::hasInstance())
        tooltip->hide();
    else
        tooltip->set(icon, text, hint, results);

    // show 0.00 instead of x.xxe-10
    if(found.what == catcher::CatchedGrid)
        fuzzyNull(&globalpos);

    // the object that is being drawn at the moment
    drawCurrentObject(p, cursorpos);

    if(toDraw == Colin::drawBeam || toDraw == Colin::drawNode)
    {
        const unitSettings &units = unitSettings::instance();
        drawing::drawCursor(p, rect(), cursorpos, units.shortText(globalpos.x()) + " m", units.shortText(globalpos.y()) + " m", vS->ink(), palette());
    }
}

void viewport::drawCurrentObject(QPainter *p, const QPointF &cursorpos)
{
    if(vS->toClip() == Colin::pasteRequest)
    {
        QTransform t(globalMatrix().m11(), 0, 0,
                     0, globalMatrix().m22(), 0,
                     cursorpos.x(), cursorpos.y(), 1);

        toPaste_->setScaleM(tw->scaleM());
        toPaste_->setScaleP(tw->scaleP());
        toPaste_->setScaleLineLoad(tw->scaleLineLoad());

        sPainter.drawStruct(*toPaste_, p, t,
                            Colin::beam |
                                Colin::numbers |
                                Colin::nload |
                                Colin::support |
                                Colin::joint);
        return;
    }
    else if(vS->toClip() == Colin::copybasePointRequest ||
            vS->toClip() == Colin::cutbasePointRequest)
    {
        return;
    }

    switch(vS->toDraw())
    {
    case Colin::drawBeam:
        if(tw->lastObjectNode() > -1)
        {
            QPointF oldpos = globalMatrix().map(tw->node(tw->lastObjectNode()).toQPointF());
            p->setPen(QPen(vS->ink(), 1, Qt::DashLine));
            p->drawLine(oldpos, cursorpos);
        }
        return;
    case Colin::drawSelec:
    case Colin::drawZoomRect:
        if(this->lastMouseButtons == Qt::LeftButton)
            drawing::drawFrame(p, lastMousePosition, mapFromGlobal(QCursor::pos()));
        return;
    case Colin::drawDoubleLoad:
    case Colin::drawDoubleMoment:
        if(tw->lastObjectBeam() > -1)
        {
            sPainter.drawDoubleLoad(drawnLoad(globalMatrix().inverted().map(cursorpos)), globalMatrix().map(tw->beam(tw->lastObjectBeam()).toQLineF()));
            p->setPen(vS->ink());
        }
        return;
    case Colin::drawNLoad:
    case Colin::drawMoment:
    case Colin::drawDisplacement:
    case Colin::drawRotation:
        if(tw->lastObjectNode() > -1)
        {
            sPainter.drawNodeLoad(drawnLoad(globalMatrix().inverted().map(cursorpos)), globalMatrix().map(tw->lastObjectClick()));
            p->setPen(vS->ink());
        }
        return;
    case Colin::drawILoad:
    case Colin::drawDLoad:
    case Colin::drawULoad:
        if(tw->lastObjectBeam() > -1)
        {
            Load l = drawnLoad(globalMatrix().inverted().map(cursorpos));
            l.setShape(l.outline(tw->beam(l.at()).toQLineF(), tw->scaleLineLoad()));
            sPainter.drawStLoad(l);
        }
        return;
    default:
        return;
    }
}

// The load that is drawn with the mouse, from the last click to pos
Load viewport::drawnLoad(const QPointF &pos) const
{
    QPointF d = tw->lastObjectClick() - pos;
    fuzzyNull(&d);
    // the arc is as long as the way of the mouse, a rotation ends when it is full
    const bool isRotation = vS->toDraw() == Colin::drawRotation;
    const double zoom = globalMatrix().m11();
    double length = QLineF(QPointF(), d).length() * zoom;
    if(isRotation)
        length = qMin(length, qDegreesToRadians(structPainter::fullArc) * structPainter::momentRad);
    const double M = (d.x() > 0 ? 1 : -1) * length / catcher::arcScale(*tw, isRotation, zoom);

    Load l;
    l.setSet(tw->currentLoadSet());
    l.setBeam(tw->lastObjectBeam());
    l.setP(d / catcher::instance().loadScale(*tw));
    switch(vS->toDraw())
    {
    case Colin::drawNLoad:
        l.setTyp(Load::nodeLoad);
        l.setBeam(tw->lastObjectNode());
        break;
    case Colin::drawMoment:
        l.setTyp(Load::moment);
        l.setBeam(tw->lastObjectNode());
        l.setP(QPointF());
        l.setM(M);
        break;
    case Colin::drawDisplacement:
        l.setTyp(Load::forcedDisplacement);
        l.setBeam(tw->lastObjectNode());
        break;
    case Colin::drawRotation:
        l.setTyp(Load::forcedRotation);
        l.setBeam(tw->lastObjectNode());
        l.setP(QPointF());
        l.setM(M);
        break;
    case Colin::drawILoad:
        l.setTyp(Load::increasingLinearLoad);
        break;
    case Colin::drawDLoad:
        l.setTyp(Load::decreasingLinearLoad);
        break;
    case Colin::drawDoubleLoad:
    case Colin::drawDoubleMoment:
    {
        const Beam &b = tw->beam(tw->lastObjectBeam());
        const bool left = b.leftNodeI() == tw->lastObjectNode();
        if(vS->toDraw() == Colin::drawDoubleMoment)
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
catcher::CatchCases viewport::drawnLoadSnap() const
{
    return catcher::instance().CasesForAction(vS->toDraw()) &
           ~(catcher::CatchedNode | catcher::CatchedBeam | catcher::CatchedMiddle | catcher::CatchedBeamEnd);
}

void viewport::addDrawnLoad(const QPointF &p)
{
    const QPointF end = catcher::instance().catchAt(*tw, p, drawnLoadSnap(), globalMatrix()).at;
    const Load l = drawnLoad(globalMatrix().inverted().map(end));
    tw->beginScript(tr("add load"));
    tw->addLoad(l);
    tw->prepareFor(l);
    tw->endScript();
    tw->setlastObjectBeam(-1);
    tw->setlastObjectNode(-1);
}

void viewport::zoomClick(const QPointF &p)
{
    QWheelEvent e(p, QPointF(QCursor::pos()), QPoint(),
                  QPoint(0, int(2 * (15. * 8) * ((vS->toDraw() == Colin::drawZoomIn) ? 1 : -1))),
                  QApplication::mouseButtons(), QApplication::keyboardModifiers(),
                  Qt::NoScrollPhase, false);

    wheelEvent(&e);
}

// Zoom factor for one wheel event. One notch (120) zooms by zoomfactor, n whole
// notches as before. Qt 6 also delivers smaller steps (touchpads, smooth
// scrolling) and 0 for horizontal scrolling; the old integer division turned
// those into a factor of 0 or infinity, which broke the view matrix.
static double wheelFactor(int angleDelta)
{
    const double steps = angleDelta / (15. * 8);
    if(qAbs(steps) < 1.)
        return pow(zoomfactor, steps);
    if(steps > 0)
        return zoomfactor * steps;
    return -1.0 / (zoomfactor * steps);
}

void viewport::wheelEvent(QWheelEvent *e)
{
    const double factor = wheelFactor(e->angleDelta().y());

    const Colin::Elements scaled = viewPortSettings::instance().wheelMod(e->modifiers());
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
void viewport::zoomAt(const QPointF &p, const double &factor)
{
    if((globalMatrix().m11() < minZoomfactor && factor < 1) ||
       (globalMatrix().m11() > maxZoomfactor && factor > 1))
        return;

    setGlobalMatrix(globalMatrix() * QTransform(factor, 0, 0, factor,
                                                p.x() * (1 - factor), p.y() * (1 - factor)));
}

QTransform viewport::viewToPixels() const
{
    return QTransform(sizeUnit(), 0, 0, sizeUnit(), width() / 2., height() / 2.);
}

void viewport::setGlobalMatrix(const QTransform &m)
{
    view_ = m * viewToPixels().inverted();
    emit viewMoved();
}

bool viewport::isTopLeft() const
{
    return geometry().topLeft().manhattanLength() < 50;
}

void viewport::moveEvent(QMoveEvent *)
{
    combinations->allowToShow(isTopLeft());
}

void viewport::placeSelectors()
{
    // the selection of the results is right below the combinations, both are below the scale of the grid
    const QPoint corner(edge - selectorBox::offset, 24);
    combinations->move(corner);
    selec->move(corner + QPoint(0, combinations->isHidden() ? 0 : combinations->height() + 6));
}

void viewport::resizeEvent(QResizeEvent *)
{
    combinations->allowToShow(isTopLeft());
}

// for copy and paste: a node, a point of the grid or just where the mouse is
QPointF viewport::basePointAt(QPointF p) const
{
    const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchedNode | catcher::CatchedGrid, globalMatrix());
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

void viewport::mousePressEvent(QMouseEvent *e)
{
    writeOpenCell();
    QPointF p = e->position();
    if(vS->toClip() != Colin::noRequest && e->button() != Qt::LeftButton)
    {
        removeToPaste(); // like Esc
        return;
    }
    if(vS->toClip() == Colin::pasteRequest)
    {
        vS->setClipBoard(Colin::noRequest);

        tw->mergeWith(toPaste_, basePointAt(p));
        delete toPaste_;
        toPaste_ = 0;
        return;
    }
    else if(vS->toClip() == Colin::pasteLoadRequestBeam ||
            vS->toClip() == Colin::pasteLoadRequestNode)
    {
        const catcher::CatchCase target = vS->toClip() == Colin::pasteLoadRequestBeam ? catcher::CatchedBeam : catcher::CatchedNode;
        const catcher::Catch found = catcher::instance().catchAt(*tw, p, target, globalMatrix(), true);

        if(found.what != catcher::CatchedNothing)
        {
            tw->beginScript(tr("paste"));
            Load l = toPaste_->load(0);
            l.setBeam(found.object);
            if(l.set() >= 0)
            {
                // the load set with the same name, a new one if there is none
                const LoadSet &b = toPaste_->loadSet(l.set());
                int set = tw->getLoadSetIDbyName(b.name());
                if(set == -1)
                    set = tw->addLoadSet(b);
                l.setSet(set);
            }
            tw->addLoad(l);
            tw->prepareFor(l);
            tw->endScript();
            removeToPaste();
        }
        return;
    }
    else if(vS->toClip() == Colin::copybasePointRequest ||
            vS->toClip() == Colin::cutbasePointRequest)
    {
        emit basePoint(basePointAt(p)); // copy and cut need one
        vS->setClipBoard(Colin::noRequest);
        return;
    }

    // no copy or paste is pending, do the normal actions

    if(e->button() != Qt::LeftButton && e->button() != Qt::RightButton)
        return;

    if(lastMouseButtons == Qt::LeftButton && vS->toDraw() == Colin::drawMove)
        endMove(); // another button is pressed while dragging

    lastMousePosition = e->pos();
    lastMouseButtons = e->button();
    if(e->deviceType() == QInputDevice::DeviceType::TouchScreen &&
       (vS->toDraw() == Colin::drawMove || vS->toDraw() == Colin::drawSelec)) // the others draw at once
        hold.start(QApplication::styleHints()->mousePressAndHoldInterval(), this);

    // right click: open the menus
    if(e->buttons().testFlag(Qt::RightButton))
    {
        openMenu(e->pos());
        return;
    }

    // left click: draw and move objects

    if((vS->toDraw() & Colin::drawSupport) == Colin::drawSupport)
    {
        addSupport(p);
        return;
    }
    switch(vS->toDraw())
    {
    case Colin::drawMove:
        setCursor(Qt::ClosedHandCursor);
        findMoveObject(p);
        return;
    case Colin::drawDoubleLoad:
    case Colin::drawDoubleMoment:
        addDoubleLoad(p);
        return;
    case Colin::drawNode:
        addNode(p);
        return;
    case Colin::drawBeam:
        addBeam(p);
        return;
    case Colin::drawNLoad:
    case Colin::drawMoment:
    case Colin::drawDisplacement:
    case Colin::drawRotation:
        addNLoad(p);
        return;
    case Colin::drawILoad:
    case Colin::drawULoad:
    case Colin::drawDLoad:
        addSLoad(p);
        return;
    case Colin::drawTemp:
        addTemp(p);
        return;
    case Colin::drawZoomIn:
    case Colin::drawZoomOut:
        zoomClick(p);
        return;
    case Colin::drawJointN:
    case Colin::drawJointQ:
    case Colin::drawJointM:
        addJoint(p);
        return;
    default:
        return;
    }
}

// a finger that does not move is the right mouse button
void viewport::timerEvent(QTimerEvent *)
{
    hold.stop();
    lastMouseButtons = Qt::NoButton;
    if(vS->toDraw() == Colin::drawMove)
        endMove();
    openMenu(lastMousePosition);
}

void viewport::openMenu(const QPoint &at)
{
    const catcher::Catch found = catcher::instance().catchAt(*tw, at, visibleOnly(catcher::CatchStdSelect), globalMatrix(), true);
    const QPoint pos = mapToGlobal(at);
    switch(found.what)
    {
    case catcher::CatchedNode:
        objectMenu::openNode(tw, found.object, pos, this);
        return;
    case catcher::CatchedBeam:
        objectMenu::openBeam(tw, found.object, pos, this);
        return;
    case catcher::CatchedTemp:
    case catcher::CatchedLoad:
        objectMenu::openLoad(tw, found.object, pos, this);
        return;
    default:
        objectMenu::openEmpty(pos, this);
        return;
    }
}

void viewport::endMove()
{
    if(tw->lastObjectLoad() >= 0)
        tw->prepareFor(tw->load(tw->lastObjectLoad()));
    tw->endMove();
    tw->setlastObjectBeam(-1);
    tw->setlastObjectNode(-1);
    tw->setlastObjectLoad(-1);
    movingObject = catcher::CatchedNothing;
    setCursor(Qt::OpenHandCursor);
}

// the moved object can be deleted or undone while the mouse button is pressed
void viewport::endMoveOfErased()
{
    if(movingObject == catcher::CatchedNothing || lastMouseButtons != Qt::LeftButton)
        return;
    if((movingObject == catcher::CatchedNode ? tw->lastObjectNode() : tw->lastObjectLoad()) >= 0)
        return;
    lastMouseButtons = Qt::NoButton;
    endMove();
}

void viewport::mouseReleaseEvent(QMouseEvent *e)
{
    hold.stop();
    const bool wasPressed = lastMouseButtons == Qt::LeftButton; // not by the click that pastes or sets a base point
    lastMouseButtons = Qt::NoButton;
    if(!wasPressed)
        return;

    const QRect r = QRect(lastMousePosition, e->pos()).normalized();
    const bool isClick = (e->pos() - lastMousePosition).manhattanLength() < QApplication::startDragDistance();
    switch(vS->toDraw())
    {
    case Colin::drawMove:
        endMove();
        return;
    case Colin::drawSelec:
        if(isClick)
            selectNearest(e->position());
        else
            selectRect(r);
        return;
    case Colin::drawZoomRect:
        if(!isClick)
            zoomRect(globalMatrix().inverted().mapRect(QRectF(r)), size());
        return;
    default:
        return;
    }
}

void viewport::mouseMoveEvent(QMouseEvent *e)
{
    if(hold.isActive())
    {
        if((e->pos() - lastMousePosition).manhattanLength() < QApplication::startDragDistance())
            return;
        hold.stop();
    }
    if(lastMouseButtons == Qt::LeftButton)
    {
        if(vS->toDraw() == Colin::drawMove)
        {
            const bool movesToObject = movingObject == catcher::CatchedLoad || movingObject == catcher::CatchedTemp;
            const catcher::Catch found = catcher::instance().catchAt(*tw, e->position(), moveSnap(), globalMatrix(), movesToObject);
            QPointF p = globalMatrix().inverted().map(found.at);
            switch(movingObject)
            {
            case catcher::CatchedNothing:
                translate(e->pos() - lastMousePosition);
                break;
            case catcher::CatchedNode:
                fuzzyNull(&p);
                tw->beginMove();
                tw->moveNode(tw->lastObjectNode(), p);
                break;
            case catcher::CatchedLoad:
            case catcher::CatchedTemp:
                if(found.what != catcher::CatchedNothing && tw->load(tw->lastObjectLoad()).at() != found.object)
                {
                    tw->beginMove();
                    tw->setPos(tw->lastObjectLoad(), found.object);
                }
                break;
            case catcher::CatchedLoadHotSpot:
            {
                Load l = tw->load(tw->lastObjectLoad());
                l.setP((tw->lastObjectClick() - p) / catcher::instance().loadScale(*tw));
                tw->beginMove();
                tw->editLoad(tw->lastObjectLoad(), l);
                break;
            }
            default:
                break;
            }
        }
    }

    if(vS->toDraw() == Colin::drawMove && this->lastMouseButtons == Qt::LeftButton)
        lastMousePosition = e->pos();
    update();
}

void viewport::translate(const QPoint &p)
{
    setGlobalMatrix(globalMatrix() * QTransform::fromTranslate(p.x(), p.y()));
}

void viewport::setDrawCursor(Colin::Action a)
{
    if(lastMouseButtons == Qt::LeftButton && movingObject != catcher::CatchedNothing)
        endMove();
    lastMouseButtons = Qt::NoButton;

    if(a == Colin::drawMove)
    {
        setCursor(QCursor(Qt::OpenHandCursor));
    }
    else if(a == Colin::drawSelec)
    {
        setCursor(QCursor(Qt::ArrowCursor));
    }
    else if(a == Colin::drawBeam || a == Colin::drawNode)
    {
        QPixmap p(1, 1);
        p.fill(QColor(0, 0, 0, 0));
        setCursor(QCursor(p));
    }
    else if((a & Colin::drawSupport) == Colin::drawSupport ||
            (a & Colin::drawJoint) == Colin::drawJoint ||
            Colin::testForLoad(a) ||
            a == Colin::drawTemp)
    {
        int hotspot = 15;
        QPixmap cpix(hotspot + 32, hotspot + 32);
        cpix.fill(QColor(0, 0, 0, 0));
        QPainter p(&cpix);
        p.setPen(vS->ink());
        p.drawLine(hotspot, 0, hotspot, hotspot * 2);
        p.drawLine(0, hotspot, hotspot * 2, hotspot);
        p.drawRect(hotspot - 3, hotspot - 3, 6, 6);
        colinIcons::instance().icon(a).paint(&p, hotspot, hotspot, 32, 32);
        setCursor(QCursor(cpix, 15, 15));
    }
    else if((a & Colin::drawZoom) == Colin::drawZoom)
    {
        const QIcon icon = colinIcons::instance().icon(a == Colin::drawZoomRect ? Colin::drawZoom : a);
        setCursor(QCursor(icon.pixmap(QSize(32, 32)), 22, 10));
    }

    termoValueWidget::finish(); // also if the temperature is chosen again

    update();
}

void viewport::setClipCursor(Colin::clipboardAction a)
{
    if(a == Colin::noRequest)
    {
        setDrawCursor(vS->toDraw());
    }
    else if(a == Colin::copybasePointRequest ||
            a == Colin::cutbasePointRequest ||
            a == Colin::pasteRequest ||
            a == Colin::pasteLoadRequestBeam ||
            a == Colin::pasteLoadRequestNode)
    {
        setCursor(QCursor(Qt::CrossCursor));
        update();
    }
}

void viewport::renewCursor()
{
    setClipCursor(vS->toClip());
}

// without the loads if this viewport does not show them
catcher::CatchCases viewport::visibleOnly(const catcher::CatchCases &c) const
{
    if(vS->elements(id()).testFlag(Colin::nload))
        return c;
    return c & ~(catcher::CatchedLoad | catcher::CatchedLoadHotSpot | catcher::CatchedTemp);
}

// What the moved object snaps to, nothing if the view is moved
catcher::CatchCases viewport::moveSnap() const
{
    switch(movingObject)
    {
    case catcher::CatchedNode:
        return catcher::CatchedGrid;
    case catcher::CatchedLoad:
    case catcher::CatchedTemp:
        return tw->load(tw->lastObjectLoad()).isOnBeam() ? catcher::CatchedBeam : catcher::CatchedNode;
    case catcher::CatchedLoadHotSpot:
        if(tw->load(tw->lastObjectLoad()).isDistributed())
            return catcher::CatchedOrthoGlob | catcher::CatchedOrthoLokal | catcher::CatchedGrid;
        return catcher::CatchedOrthoGlob | catcher::CatchedGrid;
    default:
        return catcher::CatchedNothing;
    }
}

void viewport::findMoveObject(const QPointF &p)
{
    const catcher::Catch found = catcher::instance().catchAt(*tw, p, visibleOnly(catcher::CatchStdMove), globalMatrix(), true);
    if(found.what != catcher::CatchedNothing)
        tw->setlastObjectClick(globalMatrix().inverted().map(found.at));
    movingObject = found.what;
    QPixmap movingPix(QSize(3 * 32, 32));
    movingPix.fill(QColor(0, 0, 0, 0));
    QPainter painter(&movingPix);
    colinIcons::instance().icon(Colin::drawMove).paint(&painter, 32, 0, 32, 32);
    switch(found.what)
    {
    case catcher::CatchedNode:
        tw->setlastObjectNode(found.object);
        colinIcons::instance().icon(Colin::drawNode).paint(&painter, 64, 0, 32, 32);
        break;
    case catcher::CatchedLoad:
    case catcher::CatchedTemp:
        tw->setlastObjectLoad(found.object);
        colinIcons::instance().icon(tw->load(found.object).typ()).paint(&painter, 64, 0, 32, 32);
        break;
    case catcher::CatchedLoadHotSpot:
        tw->setlastObjectLoad(found.object);
        if(tw->load(found.object).isOnBeam())
            tw->setlastObjectBeam(tw->load(found.object).at());
        else
            tw->setlastObjectNode(tw->load(found.object).at());
        // where the load touches the beam or node
        tw->setlastObjectClick(tw->load(found.object).hotSpot() + QPointF(tw->load(found.object).Px(), tw->load(found.object).Pz()) * catcher::instance().loadScale(*tw));
        colinIcons::instance().icon(tw->load(found.object).typ()).paint(&painter, 64, 0, 32, 32);
        break;
    default:
        break;
    }
    if(found.what != catcher::CatchedNothing)
    {
        setCursor(QCursor(movingPix));
    }
}

// the node that was found, or a new one at this place
int viewport::nodeAt(const catcher::Catch &found)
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

void viewport::addNode(const QPointF &p)
{
    nodeAt(catcher::instance().catchAt(*tw, p, catcher::CatchStdNode, globalMatrix()));
}

void viewport::addBeam(const QPointF &p)
{
    const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchStdBeam, globalMatrix());
    const int first = tw->lastObjectNode();
    if(first == -1)
    {
        tw->setlastObjectNode(nodeAt(found));
        return;
    }
    if(found.what == catcher::CatchedNode && found.object == first)
        return;

    tw->beginScript(tr("add beam"));
    const int second = nodeAt(found);
    tw->addBeam(Beam(tw, first, second, LIB.currentMaterial(), LIB.currentCrossSection()));
    tw->endScript();
    tw->setlastObjectNode(second);
}

void viewport::addSupport(const QPointF &p)
{
    const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchStdSupport, globalMatrix(), true);
    if(found.what == catcher::CatchedNode)
        tw->setSupport(found.object, Support(vS->toDraw()));
}

void viewport::addNLoad(const QPointF &p)
{
    if(tw->lastObjectNode() < 0)
    {
        const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchStdLoad, globalMatrix(), true);
        if(found.what == catcher::CatchedNode || found.what == catcher::CatchedBeam || found.what == catcher::CatchedMiddle)
        {
            tw->setlastObjectNode(nodeAt(found));
            tw->setlastObjectClick(tw->node(tw->lastObjectNode()).toQPointF());
        }
    }
    else
        addDrawnLoad(p);
}

void viewport::addSLoad(const QPointF &p)
{
    if(tw->lastObjectBeam() < 0)
    {
        const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchedBeam, globalMatrix(), true);
        tw->setlastObjectBeam(found.object);
        tw->setlastObjectClick(globalMatrix().inverted().map(found.at));
    }
    else
        addDrawnLoad(p);
}

void viewport::addTemp(const QPointF &p)
{
    termoValueWidget::finish(); // the one of the beam before
    const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchStdSLoad, globalMatrix(), true);
    if(found.what == catcher::CatchedBeam)
    {
        tw->setlastObjectBeam(found.object);
        termoValueWidget *termo = new termoValueWidget(this);
        termo->show();
        termo->move(globalMatrix().map(tw->beam(found.object).middleP()).toPoint() - QPoint(25, 120));
        connect(termo, &termoValueWidget::chosen, this, &viewport::newTemp);
    }
}

void viewport::addJoint(const QPointF &p)
{
    int joint = Beam::Nl;
    if(vS->toDraw() == Colin::drawJointQ)
        joint = Beam::Ql;
    if(vS->toDraw() == Colin::drawJointM)
        joint = Beam::Ml;

    const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchStdJoint, globalMatrix(), true);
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

void viewport::addDoubleLoad(const QPointF &p)
{
    if(tw->lastObjectBeam() < 0)
    {
        const catcher::Catch found = catcher::instance().catchAt(*tw, p, catcher::CatchStdDLoad, globalMatrix(), true);
        if(found.what == catcher::CatchedBeamEnd)
        {
            const Beam &b = tw->beam(found.object);
            tw->setlastObjectBeam(found.object);
            tw->setlastObjectNode(found.isRight ? b.rightNodeI() : b.leftNodeI());
            tw->setlastObjectClick(tw->node(tw->lastObjectNode()).toQPointF());
        }
    }
    else
        addDrawnLoad(p);
}

// Ctrl or Shift: objects are added to the selection
static bool keepsSelection()
{
    return QApplication::keyboardModifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
}

void viewport::selectNearest(const QPointF &p)
{
    const catcher::Catch found = catcher::instance().catchAt(*tw, p, visibleOnly(catcher::CatchStdSelect), globalMatrix(), true);
    if(!keepsSelection())
    {
        blockSignals(true);
        tw->deselectAll();
        blockSignals(false);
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

void viewport::selectRect(const QRect &r)
{
    tw->selectRect(globalMatrix().inverted().mapRect(QRectF(r)), keepsSelection(), vS->elements(id()).testFlag(Colin::nload));
}

void viewport::zoomRect(const QRectF &r, const QSizeF &size, bool keepSpace)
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

void viewport::newTemp(double val, Load::form typ)
{
    if(tw->lastObjectBeam() < 0) // undo has removed the beam
        return;

    const bool change = typ == Load::tempChange;
    tw->addLoad(Load(typ, tw->lastObjectBeam(), change ? val : 0, change ? 0 : val, 0, tw->currentLoadSet()));
    tw->setlastObjectBeam(-1);
}
