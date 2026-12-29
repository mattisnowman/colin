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
    int aditional = -1;
    const int first = catcher::instance().doYourWork(*tw, &cursorpos, &cC, globalMatrix(), &aditional, always);
    QPointF globalpos = globalMatrix().inverted().map(cursorpos);

    // set the tooltip
    const colinIcons &icons = colinIcons::instance();
    QIcon icon = cC == catcher::CatchedNothing ? QIcon() : icons.icon(cC);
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
    else if(drawsLoad && cC == catcher::CatchedNothing)
    {
        icon = icons.icon(toDraw);
        text = loadText(drawnLoad(globalpos));
    }
    else if(toDraw == Colin::drawMove && movingObject == catcher::CatchedLoadHotSpot && cC != catcher::CatchedOrthoLokal)
    {
        Load l = tw->load(tw->lastObjectLoad());
        l.setP((tw->lastObjectClick() - globalpos) / catcher::instance().loadScale(*tw));
        icon = icons.icon(l.typ());
        text = loadText(l);
    }
    else
        switch(cC)
        {
        case catcher::CatchedNode:
            text = tr("node #") + QString::number(first);
            hint = tr("drag to move the node");
            if(hasResults)
                results = nodeResults(this, tw, first);
            break;
        case catcher::CatchedBeam:
        case catcher::CatchedMiddle:
            text = tr("beam #") + QString::number(first);
            if(hasResults)
                results = beamResults(this, tw, first, tw->beam(first).transform().inverted().map(globalpos).x());
            break;
        case catcher::CatchedCrossing:
            text = tr("beam #") + QString::number(first) + "\n" + tr("beam #") + QString::number(aditional);
            break;
        case catcher::CatchedLoadHotSpot:
        case catcher::CatchedLoad:
            icon = icons.icon(tw->load(first).typ());
            text = tr("load #") + QString::number(first);
            hint = cC == catcher::CatchedLoad ? tr("drag to move the load") : tr("drag to change the load");
            break;
        case catcher::CatchedTemp:
            text = tr("temperature #") + QString::number(first);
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
                            aditional == 0 ? tr("left") : tr("right"),
                            QString::number(first));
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
    if(cC == catcher::CatchedGrid)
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

void viewport::addDrawnLoad(QPointF p)
{
    catcher::CatchCases cC = drawnLoadSnap();
    catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix());
    const Load l = drawnLoad(globalMatrix().inverted().map(p));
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
    catcher::CatchCases cC = catcher::CatchedNode | catcher::CatchedGrid;
    const int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix());
    if(cC == catcher::CatchedNode)
        return tw->node(catched).toQPointF();
    p = globalMatrix().inverted().map(p);
    if(cC == catcher::CatchedGrid)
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
        catcher::CatchCases cC;

        if(vS->toClip() == Colin::pasteLoadRequestBeam)
            cC = catcher::CatchedBeam;
        else
            cC = catcher::CatchedNode;
        int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true);

        if(cC != catcher::CatchedNothing)
        {
            tw->beginScript(tr("paste"));
            Load l = toPaste_->load(0);
            l.setBeam(catched);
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
    catcher::CatchCases cC = visibleOnly(catcher::CatchStdSelect);
    QPointF p = at;
    int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true);
    const QPoint pos = mapToGlobal(at);
    switch(cC)
    {
    case catcher::CatchedNode:
        objectMenu::openNode(tw, catched, pos, this);
        return;
    case catcher::CatchedBeam:
        objectMenu::openBeam(tw, catched, pos, this);
        return;
    case catcher::CatchedTemp:
    case catcher::CatchedLoad:
        objectMenu::openLoad(tw, catched, pos, this);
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
            QPointF p = e->position();
            catcher::CatchCases cC = moveSnap();
            int catched = -1;
            if(cC != catcher::CatchedNothing)
                catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, movingObject == catcher::CatchedLoad || movingObject == catcher::CatchedTemp);
            p = globalMatrix().inverted().map(p);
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
                if(cC != catcher::CatchedNothing && tw->load(tw->lastObjectLoad()).at() != catched)
                {
                    tw->beginMove();
                    tw->setPos(tw->lastObjectLoad(), catched);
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

void viewport::findMoveObject(QPointF p)
{
    catcher::CatchCases cC = visibleOnly(catcher::CatchStdMove);
    int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true);
    if(cC != catcher::CatchedNothing)
        tw->setlastObjectClick(globalMatrix().inverted().map(p));
    movingObject = cC;
    QPixmap movingPix(QSize(3 * 32, 32));
    movingPix.fill(QColor(0, 0, 0, 0));
    QPainter painter(&movingPix);
    colinIcons::instance().icon(Colin::drawMove).paint(&painter, 32, 0, 32, 32);
    switch(cC)
    {
    case catcher::CatchedNode:
        tw->setlastObjectNode(catched);
        colinIcons::instance().icon(Colin::drawNode).paint(&painter, 64, 0, 32, 32);
        break;
    case catcher::CatchedLoad:
    case catcher::CatchedTemp:
        tw->setlastObjectLoad(catched);
        colinIcons::instance().icon(tw->load(catched).typ()).paint(&painter, 64, 0, 32, 32);
        break;
    case catcher::CatchedLoadHotSpot:
        tw->setlastObjectLoad(catched);
        if(tw->load(catched).isOnBeam())
            tw->setlastObjectBeam(tw->load(catched).at());
        else
            tw->setlastObjectNode(tw->load(catched).at());
        // where the load touches the beam or node
        tw->setlastObjectClick(tw->load(catched).hotSpot() + QPointF(tw->load(catched).Px(), tw->load(catched).Pz()) * catcher::instance().loadScale(*tw));
        colinIcons::instance().icon(tw->load(catched).typ()).paint(&painter, 64, 0, 32, 32);
        break;
    default:
        break;
    }
    if(cC != catcher::CatchedNothing)
    {
        setCursor(QCursor(movingPix));
    }
}

// the node at p, with what the catcher found there. There is a new one if it was no node
int viewport::nodeAt(const QPointF &p, const catcher::CatchCases &cC, const int &catched, const int &aditional)
{
    QPointF pos = globalMatrix().inverted().map(p);
    switch(cC)
    {
    case catcher::CatchedNode:
        return catched;
    case catcher::CatchedBeam:
    case catcher::CatchedMiddle:
        return tw->splitBeams({catched}, pos);
    case catcher::CatchedCrossing:
        return tw->splitBeams({catched, aditional}, pos);
    case catcher::CatchedGrid:
        fuzzyNull(&pos);
        break;
    default:
        break;
    }
    return tw->addNode(Node(pos.x(), pos.y()));
}

void viewport::addNode(QPointF p)
{
    int aditional = -1;
    catcher::CatchCases cC = catcher::CatchStdNode;
    const int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), &aditional);
    nodeAt(p, cC, catched, aditional);
}

void viewport::addBeam(QPointF p)
{
    int aditional = -1;
    catcher::CatchCases cC = catcher::CatchStdBeam;
    const int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), &aditional);
    const int first = tw->lastObjectNode();
    if(first == -1)
    {
        tw->setlastObjectNode(nodeAt(p, cC, catched, aditional));
        return;
    }
    if(cC == catcher::CatchedNode && catched == first)
        return;

    tw->beginScript(tr("add beam"));
    const int second = nodeAt(p, cC, catched, aditional);
    tw->addBeam(Beam(tw, first, second, LIB.currentMaterial(), LIB.currentCrossSection()));
    tw->endScript();
    tw->setlastObjectNode(second);
}

void viewport::addSupport(QPointF p)
{
    catcher::CatchCases cC = catcher::CatchStdSupport;
    const int i = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true);

    if(i != -1)
    {
        tw->setSupport(i, Support(vS->toDraw()));
    }
}

void viewport::addNLoad(QPointF p)
{
    if(tw->lastObjectNode() < 0)
    {
        catcher::CatchCases cC = catcher::CatchStdLoad;
        const int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true);
        if(cC == catcher::CatchedNode || cC == catcher::CatchedBeam || cC == catcher::CatchedMiddle)
        {
            tw->setlastObjectNode(nodeAt(p, cC, catched));
            tw->setlastObjectClick(tw->node(tw->lastObjectNode()).toQPointF());
        }
    }
    else
        addDrawnLoad(p);
}

void viewport::addSLoad(QPointF p)
{
    if(tw->lastObjectBeam() < 0)
    {
        catcher::CatchCases cC = catcher::CatchedBeam;
        tw->setlastObjectBeam(catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true));
        tw->setlastObjectClick(globalMatrix().inverted().map(p));
    }
    else
        addDrawnLoad(p);
}

void viewport::addTemp(QPointF p)
{
    termoValueWidget::finish(); // the one of the beam before
    catcher::CatchCases cC = catcher::CatchStdSLoad;
    int nextObject = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true);
    if(cC == catcher::CatchedBeam)
    {
        tw->setlastObjectBeam(nextObject);
        termoValueWidget *termo = new termoValueWidget(this);
        termo->show();
        termo->move(globalMatrix().map(tw->beam(nextObject).middleP()).toPoint() - QPoint(25, 120));
        connect(termo, &termoValueWidget::chosen, this, &viewport::newTemp);
    }
}

void viewport::addJoint(QPointF p)
{
    int joint = Beam::Nl;
    if(vS->toDraw() == Colin::drawJointQ)
        joint = Beam::Ql;
    if(vS->toDraw() == Colin::drawJointM)
        joint = Beam::Ml;

    catcher::CatchCases cC = catcher::CatchStdJoint;
    int right = 0; // end of the beam
    const int catched = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), &right, true);
    if(cC == catcher::CatchedBeamEnd)
    {
        tw->setJoint(catched, joint + 3 * right, true);
    }
    else if(cC == catcher::CatchedMiddle || cC == catcher::CatchedBeam)
    {
        tw->beginScript(tr("add hinge"));
        nodeAt(p, cC, catched);
        tw->setJoint(tw->beam_n() - 1, joint, true); // the new beam starts at the new node
        tw->endScript();
    }
}

void viewport::addDoubleLoad(QPointF p)
{
    if(tw->lastObjectBeam() < 0)
    {
        catcher::CatchCases cC = catcher::CatchStdDLoad;
        int position = 0;
        int beamNr = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), &position, true);
        if(cC == catcher::CatchedBeamEnd)
        {
            tw->setlastObjectBeam(beamNr);
            tw->setlastObjectNode((position == 0) ? tw->beam(beamNr).leftNodeI() : tw->beam(beamNr).rightNodeI());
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

void viewport::selectNearest(QPointF p)
{
    catcher::CatchCases cC = visibleOnly(catcher::CatchStdSelect);
    int toSelect = catcher::instance().doYourWork(*tw, &p, &cC, globalMatrix(), 0, true);
    if(!keepsSelection())
    {
        blockSignals(true);
        tw->deselectAll();
        blockSignals(false);
    }
    switch(cC)
    {
    case catcher::CatchedNode:
        tw->selectNode(toSelect, true);
        if(tw->node(toSelect).hasSupport())
            tw->selectSupport(toSelect, true);
        break;
    case catcher::CatchedBeam:
        tw->selectBeam(toSelect, true);
        break;
    case catcher::CatchedLoad:
    case catcher::CatchedTemp:
        tw->selectLoad(toSelect, true);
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
