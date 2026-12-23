/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

#include <QElapsedTimer>
#include <QStyleHints>
#include "viewport.h"

#include "objectmenu.h"
#include "resultpixmap.h"
#include "selectorbox.h"
#include "unitsettings.h"

catcher::CatchCases viewport::movingObject = catcher::CatchedNothing;

wgv_tw *viewport::toPaste_ = 0;

const double zoomfactor = 1.2;
const double maxZoomfactor = 100000.0;
const double minZoomfactor = 0.1;

const QTransform startView(0.08, 0, 0, 0.08, -0.3, -0.3); // the origin is in the upper left

const int edge = 10; // the space around the controls, as for the scale of the grid

viewport::viewport(wgv_tw *tw, int id, QWidget *parent) :
    QWidget(parent),
    tw(tw),
    id_(id),
    view_(startView)
{
    mouseIsOverChild = false;
    linker = new selectorButton(colinIcons::instance().icon(Colin::Link), this);
    linker->setCheckable(true);
    linker->setChecked(isLinked());
    maximizer = new selectorButton(colinIcons::instance().icon(Colin::Window), this);
    hider = new selectorButton(colinIcons::instance().icon(Colin::Close), this);
    allshower = new selectorButton(colinIcons::instance().icon(Colin::Windows), this);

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
    combinations = new clsSelector(tw, this);
    connect(combinations, SIGNAL(resized()),
                                 this, SLOT(placeSelectors()));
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

    connect(tw, SIGNAL(selectionChanged()),
                       this, SLOT(update()));

    connect(tw, SIGNAL(erasedNode(int)),
                       this, SLOT(endMoveOfErased()));

    connect(tw, SIGNAL(erasedLoad(int)),
                       this, SLOT(endMoveOfErased()));

    connect(tw, SIGNAL(changedScale()),
                       this, SLOT(update()));

    connect(filelist::instance().undoGroup(), SIGNAL(indexChanged(int)),
                                                     this, SLOT(update()));

    connect(linker, &selectorButton::clicked, this, [this](bool on)
            { vS->setLinked(id_, on); });

    connect(vS, &viewPortSettings::linkedChanged, this, [this]()
            { linker->setChecked(isLinked()); });

    connect(maximizer, SIGNAL(clicked()),
                              this, SLOT(emit_maximizeMe()));

    connect(hider, SIGNAL(clicked()),
                          this, SLOT(emit_hideMe()));

    connect(allshower, SIGNAL(clicked()),
                              this, SLOT(emit_showAll()));

    connect(&viewPortSettings::instance(), SIGNAL(currentActionChanged(Colin::Action)),
                                                  this, SLOT(setDrawCursor(Colin::Action)));

    connect(&viewPortSettings::instance(), SIGNAL(clipBoardActionChanged(Colin::clipboardAction)),
                                                  this, SLOT(setClipCursor(Colin::clipboardAction)));

    connect(&appearance::instance(), SIGNAL(changed()),
                                            this, SLOT(renewCursor()));

    allshower->hide();
}

void viewport::setFullyArea(bool doI)
{
    linker->setHidden(doI);
    maximizer->setHidden(doI);
    hider->setHidden(doI);
    allshower->setHidden(!doI);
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

    grid::instance().drawGrid(&p, globM, rect());

    // coordinate system in the origin

    p.setRenderHint(QPainter::Antialiasing, viewPortSettings::instance().antialiasing());
    p.translate(globM.dx(), globM.dy());
    grid::instance().drawCordsys(&p);

    // scale of the grid

    p.resetTransform();
    grid::instance().drawScale(&p, globM.m11());

    // draw the structure
    drawStruct(&p);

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
    sPainter.drawStruct(*tw, p, globalMatrix(), viewPortSettings::instance().elements(id()));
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

    // snap the cursor

    int aditional = -1;
    bool unignoreableSnap = false;

    catcher::CatchCases cC;

    if((vS->toClip() == Colin::copybasePointRequest) ||
       (vS->toClip() == Colin::cutbasePointRequest) ||
       (vS->toClip() == Colin::pasteRequest))
    {
        // snap for copy & paste
        cC = catcher::CatchedNode | catcher::CatchedGrid;
    }
    else if(vS->toClip() == Colin::pasteLoadRequestBeam)
    {
        cC = catcher::CatchedBeam;
        unignoreableSnap = true;
    }
    else if(vS->toClip() == Colin::pasteLoadRequestNode)
    {
        cC = catcher::CatchedNode;
        unignoreableSnap = true;
    }
    else if(vS->toDraw() == Colin::drawMove)
    {
        cC = moveSnap();
        if(cC == catcher::CatchedNothing)
        {
            cC = catcher::CatchStdMove;
            unignoreableSnap = true;
        }
    }
    else if((vS->toDraw() & Colin::drawBearing) == Colin::drawBearing)
    {
        unignoreableSnap = true;
        cC = catcher::CatchedNode;
    }
    else if((vS->toDraw() & Colin::drawJoint) == Colin::drawJoint)
    {
        unignoreableSnap = true;
        cC = catcher::instance().CasesForAction(Colin::drawJoint);
    }
    else if(vS->toDraw() == Colin::drawSelec)
    {
        unignoreableSnap = true;
        cC = catcher::instance().CasesForAction(vS->toDraw());
    }
    else if((vS->toDraw() == Colin::drawULoad ||
             vS->toDraw() == Colin::drawILoad ||
             vS->toDraw() == Colin::drawDLoad ||
             vS->toDraw() == Colin::drawTemp) &&
            tw->lastObjectBeam() == -1)
    {
        unignoreableSnap = true;
        cC = catcher::instance().CasesForAction(vS->toDraw());
    }
    else if((vS->toDraw() == Colin::drawNLoad ||
             vS->toDraw() == Colin::drawMoment) &&
            tw->lastObjectNode() == -1)
    {
        unignoreableSnap = true;
        cC = catcher::instance().CasesForAction(vS->toDraw());
    }
    else if(vS->toDraw() == Colin::drawDoubleLoad &&
            tw->lastObjectBeam() == -1)
    {
        unignoreableSnap = true;
        cC = catcher::CatchedBeamEnd;
    }
    else
    {
        // snap for normal actions
        cC = catcher::instance().CasesForAction(vS->toDraw());
    }

    cC = visibleOnly(cC);

    // the second click of a load only gives its size and direction
    if(Colin::testForNLoad(vS->toDraw()) && tw->lastObjectNode() > -1)
        cC = cC & ~(catcher::CatchedNode | catcher::CatchedBeam | catcher::CatchedMiddle);
    if(vS->toDraw() != Colin::drawMove && tw->lastObjectBeam() > -1)
        cC = cC & ~(catcher::CatchedBeam | catcher::CatchedBeamEnd);
    int first = catcher::instance().doYourWork(&cursorpos, &cC, globalMatrix(), &aditional, unignoreableSnap);

    // set the tooltip

    // tooltips for copy & paste

    if(vS->toClip() == Colin::copybasePointRequest)
    {
        tooltip->set(colinIcons::instance().icon(Colin::Copy),
                     coordinates(globalMatrix().inverted().map(cursorpos)),
                     tr("enter base point to copy selection!"));
    }
    else if(vS->toClip() == Colin::cutbasePointRequest)
    {
        tooltip->set(colinIcons::instance().icon(Colin::Cut),
                     coordinates(globalMatrix().inverted().map(cursorpos)),
                     tr("enter base point to cut selection!"));
    }
    else if(vS->toClip() == Colin::pasteRequest)
    {
        tooltip->set(colinIcons::instance().icon(Colin::Paste),
                     coordinates(globalMatrix().inverted().map(cursorpos)),
                     tr("enter base point to paste from clipboard!"));
    }
    else if(vS->toClip() == Colin::pasteLoadRequestBeam ||
            vS->toClip() == Colin::pasteLoadRequestNode)
    {
        tooltip->set(colinIcons::instance().icon(Colin::Paste),
                     coordinates(globalMatrix().inverted().map(cursorpos)),
                     tr("enter base object to paste a load from clipboard!"));
    }
    else if(vS->toDraw() == Colin::drawTemp && termoValueWidget::hasInstance())
    {
        tooltip->hide();
    }
    else if(vS->toDraw() == Colin::drawMove && movingObject == catcher::CatchedLoadHotSpot && cC != catcher::CatchedOrthoLokal) // show local coordinates in the tooltip
    {
        QPointF local = tw->lastObjectClick() - globalMatrix().inverted().map(cursorpos);
        local /= catcher::instance().loadScale();
        const QString eh = unitSettings::instance().Peh() + (catcher::instance().isLineLoad() ? "/m" : "");
        tooltip->set(colinIcons::instance().icon(tw->load(tw->lastObjectLoad()).typ()),
                     unitSettings::instance().text(local.x() * PPREFIX) + eh + " , " +
                         unitSettings::instance().text(local.y() * PPREFIX) + eh,
                     "");
    }
    else if((vS->toDraw() == Colin::drawDoubleLoad) && tw->lastObjectBeam() > -1)
    {
        if(qApp->keyboardModifiers().testFlag(Qt::ControlModifier) ||
           qApp->keyboardModifiers().testFlag(Qt::ShiftModifier))
        {
            tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                         drawnMoment(cursorpos),
                         tr("press Shift to draw moments!"));
        }
        else
        {
            QPointF local = globalMatrix().inverted().map(cursorpos);
            const QString eh = unitSettings::instance().Peh();
            local = tw->beam(tw->lastObjectBeam()).transform().inverted().map(local);
            if(tw->lastObjectNode() == tw->beam(tw->lastObjectBeam()).rightNodeI())
                local -= QPointF(tw->beam(tw->lastObjectBeam()).l(), 0);
            local /= tw->scaleP();
            tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                         unitSettings::instance().text(local.x() * PPREFIX) + eh + ", " +
                             unitSettings::instance().text(local.y() * PPREFIX) + eh,
                         tr("press Shift to draw moments!"));
        }
    }
    else if((vS->toDraw() == Colin::drawNLoad || vS->toDraw() == Colin::drawMoment) && tw->lastObjectNode() > -1 && cC == catcher::CatchedNothing) // show local coordinates in the tooltip
    {
        if(vS->toDraw() == Colin::drawNLoad)
        {
            const QPointF local = (tw->node(tw->lastObjectNode()).toQPointF() - globalMatrix().inverted().map(cursorpos)) / tw->scaleP();
            const QString eh = unitSettings::instance().Peh();
            tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                         unitSettings::instance().text(local.x() * PPREFIX) + eh + ", " +
                             unitSettings::instance().text(local.y() * PPREFIX) + eh,
                         "");
        }
        else
        {
            tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                         drawnMoment(cursorpos),
                         "");
        }
    }
    else if(Colin::testForBLoad(vS->toDraw()) && tw->lastObjectBeam() > -1 && cC == catcher::CatchedNothing) // show local coordinates in the tooltip
    {
        QPointF local = tw->lastObjectClick() - globalMatrix().inverted().map(cursorpos);
        local /= tw->scaleLineLoad();
        tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                     unitSettings::instance().text(local.x() * PPREFIX) + unitSettings::instance().Peh() + "/m, " +
                         unitSettings::instance().text(local.y() * PPREFIX) + unitSettings::instance().Peh() + "/m",
                     "");
    }
    else
    {
        QString extend;
        QPixmap results;

        // tooltips for moving, with a text that explains how to move objects
        if(vS->toDraw() == Colin::drawMove)
        {
            if(movingObject == catcher::CatchedNothing)
            {
                switch(cC)
                {
                case catcher::CatchedNode:
                    extend = tr("press and move mouse to move node!");
                    if(!tw->activeResults().isEmpty())
                        results = nodeResults(this, tw, first);
                    break;
                case catcher::CatchedBeam:
                    if(!tw->activeResults().isEmpty())
                        results = beamResults(this, tw, first,
                                              tw->beam(first).transform().inverted().map(globalMatrix().inverted().map(cursorpos)).x());
                    break;
                case catcher::CatchedLoadHotSpot:
                    extend = tr("press and move mouse to change load!");
                    break;
                case catcher::CatchedLoad:
                    extend = tr("press and mouve mouse to move load!");
                    break;
                case catcher::CatchedTemp:
                    extend = tr("press and move mouse to move temperature!");
                    break;
                default:
                    break;
                }
            }
        }

        // tooltips for normal actions
        switch(cC)
        {
        case catcher::CatchedNothing:
            if((Colin::testForNLoad(vS->toDraw()) && tw->lastObjectNode() > -1) ||
               (Colin::testForBLoad(vS->toDraw()) && tw->lastObjectBeam() > -1))
                tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                             coordinates(globalMatrix().inverted().map(cursorpos) - tw->lastObjectClick()),
                             extend);
            else
                tooltip->set(QIcon(),
                             coordinates(globalMatrix().inverted().map(cursorpos)),
                             extend);
            break;
        case catcher::CatchedGrid:
            tooltip->set(colinIcons::instance().icon(cC),
                         coordinates(globalMatrix().inverted().map(cursorpos)),
                         extend);
            break;
        case catcher::CatchedNode:
            tooltip->set(colinIcons::instance().icon(cC),
                         tr("node # ") + QString::number(first),
                         extend, results);
            break;
        case catcher::CatchedBeam:
            tooltip->set(colinIcons::instance().icon(cC),
                         tr("beam # ") + QString::number(first),
                         extend, results);
            break;
        case catcher::CatchedLoadHotSpot:
            tooltip->set(colinIcons::instance().icon(tw->load(first).typ()),
                         tr("load # ") + QString::number(first),
                         extend);
            break;
        case catcher::CatchedLoad:
            tooltip->set(colinIcons::instance().icon(tw->load(first).typ()),
                         tr("load # ") + QString::number(first),
                         extend);
            break;
        case catcher::CatchedCrossing:
            tooltip->set(colinIcons::instance().icon(cC),
                         tr("beam # ") + QString::number(first) +
                             "\n" + tr("beam # ") + QString::number(aditional),
                         extend);
            break;
        case catcher::CatchedMiddle:
            tooltip->set(colinIcons::instance().icon(cC),
                         tr("beam # ") + QString::number(first),
                         "");
            break;
        case catcher::CatchedTemp:
            tooltip->set(colinIcons::instance().icon(cC),
                         tr("temperature # ") + QString::number(first),
                         extend);
            break;
        case catcher::CatchedOrthoGlob:
        case catcher::CatchedOrthoLokal:
        {
            const QPointF pos = globalMatrix().inverted().map(cursorpos);
            QString size;
            if(vS->toDraw() == Colin::drawBeam)
                size = unitSettings::instance().text(QLineF(tw->node(tw->lastObjectNode()).toQPointF(), pos).length()) + " m";
            else
                size = unitSettings::instance().text(QLineF(tw->lastObjectClick(), pos).length() * PPREFIX / catcher::instance().loadScale()) +
                       " " + unitSettings::instance().Peh() + (catcher::instance().isLineLoad() ? "/m" : "");
            tooltip->set(colinIcons::instance().icon(cC), tr("orthogonal! ") + size, "");
            break;
        }
        case catcher::CatchedBeamEnd:
            if((vS->toDraw() & Colin::drawJoint) == Colin::drawJoint)
            {
                tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                             tr("add joint @ ") +
                                 ((aditional == 0) ? tr("left") : tr("right")) +
                                 tr("side of beam #") +
                                 QString::number(first),
                             "");
            }
            else
            {
                tooltip->set(colinIcons::instance().icon(vS->toDraw()),
                             tr("add double load @ ") +
                                 ((aditional == 0) ? tr("left") : tr("right")) +
                                 tr("side of beam #") +
                                 QString::number(first),
                             tr("press Shift to draw moments!"));
            }
            break;
        }
    }

    QPointF globalpos = globalMatrix().inverted().map(cursorpos);

    // show 0.00 instead of x.xxe-10
    if(cC == catcher::CatchedGrid)
        fuzzyNull(&globalpos);

    // the object that is being drawn at the moment
    drawCurrentObject(p, cursorpos);

    if(vS->toDraw() == Colin::drawBeam ||
       vS->toDraw() == Colin::drawNode)
    {
        // cursor axes
        p->setPen(vS->ink());
        p->setBrush(Qt::NoBrush);
        p->setRenderHint(QPainter::Antialiasing, false);

        p->drawLine(0, cursorpos.y(), width(), cursorpos.y());
        p->drawLine(cursorpos.x(), 0, cursorpos.x(), height());
        p->drawRect(cursorpos.x() - 3, cursorpos.y() - 3, 6, 6);

        drawCoordinate(p, globalpos.y(), QPoint(4, cursorpos.y() - 4), true);
        drawCoordinate(p, globalpos.x(), QPoint(cursorpos.x() + 4, 4), false);
    }
}

// in a box like the tooltips, above or below pos
void viewport::drawCoordinate(QPainter *p, const double &value, QPoint pos, bool above)
{
    const QString text = unitSettings::instance().shortText(value) + " m";
    const QSize size = p->fontMetrics().size(Qt::TextSingleLine, text) + QSize(12, 4);
    if(above)
        pos.ry() -= size.height();
    const QRect box(pos, size);
    abstractColinToolTip::drawPanel(p, box, palette());
    p->setPen(palette().color(QPalette::WindowText));
    p->drawText(box, Qt::AlignCenter, text);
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
                                Colin::node |
                                Colin::nload |
                                Colin::bearing |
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
        {
            QLinearGradient gradm(lastMousePosition, mapFromGlobal(QCursor::pos()));
            gradm.setColorAt(0, QColor(255, 138, 0, 100));
            gradm.setColorAt(1, QColor(120, 52, 75, 100));
            p->setPen(QColor(255, 138, 0));
            p->setBrush(QBrush(gradm));
            p->drawRect(QRectF(gradm.start(), gradm.finalStop()));
        }
        return;
    case Colin::drawDoubleLoad:
        if(tw->lastObjectBeam() > -1)
        {
            const QPointF pos = globalMatrix().inverted().map(QPointF(mapFromGlobal(QCursor::pos())));
            sPainter.drawDoubleLoad(drawnLoad(pos), globalMatrix().map(tw->beam(tw->lastObjectBeam()).toQLineF()));
            p->setPen(vS->ink());
        }
        return;
    case Colin::drawNLoad:
    case Colin::drawMoment:
        if(tw->lastObjectNode() > -1)
        {
            const wgv_load l = drawnLoad(globalMatrix().inverted().map(cursorpos));
            const QPointF pos = globalMatrix().map(tw->lastObjectClick());
            if(l.typ() == wgv_load::nodeLoad)
                sPainter.drawLoad(l, pos);
            else
                sPainter.drawMoment(l, pos);
            p->setPen(vS->ink());
        }
        return;
    case Colin::drawILoad:
    case Colin::drawDLoad:
    case Colin::drawULoad:
        if(tw->lastObjectBeam() > -1)
        {
            wgv_load l = drawnLoad(globalMatrix().inverted().map(cursorpos));
            l.setShape(l.outline(tw->beam(l.at()).toQLineF(), tw->scaleLineLoad()));
            sPainter.drawStLoad(l);
        }
        return;
    default:
        return;
    }
}

// The load that is drawn with the mouse, from the last click to pos
wgv_load viewport::drawnLoad(const QPointF &pos) const
{
    QPointF d = tw->lastObjectClick() - pos;
    fuzzyNull(&d);
    const double M = (d.x() > 0 ? 1 : -1) * QLineF(QPointF(), d).length() / tw->scaleM();

    wgv_load l;
    l.setSet(tw->currentBLS());
    l.setBeam(tw->lastObjectBeam());
    l.setP(d / catcher::instance().loadScale());
    switch(vS->toDraw())
    {
    case Colin::drawNLoad:
        l.setTyp(wgv_load::nodeLoad);
        l.setBeam(tw->lastObjectNode());
        break;
    case Colin::drawMoment:
        l.setTyp(wgv_load::moment);
        l.setBeam(tw->lastObjectNode());
        l.setP(QPointF());
        l.setM(M);
        break;
    case Colin::drawILoad:
        l.setTyp(wgv_load::increasingLinearLoad);
        break;
    case Colin::drawDLoad:
        l.setTyp(wgv_load::decreasingLinearLoad);
        break;
    case Colin::drawDoubleLoad:
    {
        const wgv_beam &b = tw->beam(tw->lastObjectBeam());
        const bool left = b.leftNodeI() == tw->lastObjectNode();
        l.setTyp(left ? wgv_load::doubleLoadLeft : wgv_load::doubleLoadRight);
        if(qApp->keyboardModifiers() & (Qt::ShiftModifier | Qt::ControlModifier))
        {
            l.setP(QPointF());
            l.setM(M);
        }
        else // along and across the beam
            l.setP((b.transform().inverted().map(pos) - QPointF(left ? 0 : b.l(), 0)) / tw->scaleP());
        break;
    }
    default:
        l.setTyp(wgv_load::uniformlyDistibutedLoad);
    }
    return l;
}

QString viewport::drawnMoment(const QPointF &cursorpos)
{
    return unitSettings::instance().text(drawnLoad(globalMatrix().inverted().map(cursorpos)).M() * MPREFIX) + unitSettings::instance().Meh();
}

void viewport::addDrawnLoad(const QPointF &p)
{
    tw->addLoad(drawnLoad(globalMatrix().inverted().map(p)));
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
    // Qt turns the wheel sideways while Alt is pressed, except on the Mac
    const QPoint angle = e->angleDelta();
    const double factor = wheelFactor(e->modifiers().testFlag(Qt::AltModifier) ? angle.x() + angle.y() : angle.y());

    switch(Colin::Element(viewPortSettings::instance().wheelMod(e->modifiers()).toInt()))
    {
    case Colin::u:
        tw->setScaleU(factor * tw->scaleU());
        return;
    case Colin::N: // all loads together, their ratio is set in the scalePanel
        tw->setScaleP(factor * tw->scaleP());
        tw->setScaleLineLoad(factor * tw->scaleLineLoad());
        return;
    case Colin::M:
        tw->setScaleM(factor * tw->scaleM());
        return;
    default:
        break;
    }
    zoomAt(e->position(), factor);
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

void viewport::mousePressEvent(QMouseEvent *e)
{
    QPointF p = e->position();
    if(vS->toClip() == Colin::pasteRequest)
    {
        vS->setClipBoard(Colin::noRequest);

        catcher::CatchCases cC = catcher::CatchedNode | catcher::CatchedGrid;
        int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);

        if(cC == catcher::CatchedNode)
        {
            tw->mergeWith(toPaste_, tw->node(catched).toQPointF());
        }
        else if(cC == catcher::CatchedGrid)
        {
            p = globalMatrix().inverted().map(p);
            if(qFuzzyCompare(p.x(), static_cast<int>(p.x()) / 1))
                p.setX(static_cast<int>(p.x()) / 1);
            if(qFuzzyCompare(p.y(), static_cast<int>(p.y()) / 1))
                p.setY(static_cast<int>(p.y()) / 1);
            tw->mergeWith(toPaste_, p);
        }
        else
        {
            tw->mergeWith(toPaste_, globalMatrix().inverted().map(p));
        }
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
        int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);

        if(cC != catcher::CatchedNothing)
        {
            wgv_load l = toPaste_->load(0);
            l.setBeam(catched);
            if(l.set() >= 0)
            {
                // the load set with the same name, a new one if there is none
                const wgv_bls &b = toPaste_->bls(l.set());
                int set = tw->getBLSIDbyName(b.name());
                if(set == -1)
                    set = tw->addBLS(b);
                l.setSet(set);
            }
            tw->addLoad(l);
            removeToPaste();
        }
        return;
    }
    else if(vS->toClip() == Colin::copybasePointRequest ||
            vS->toClip() == Colin::cutbasePointRequest)
    {
        // copy and cut need a base point
        catcher::CatchCases cC = catcher::CatchedNode | catcher::CatchedGrid;
        int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);

        if(cC == catcher::CatchedNode)
        {
            emit basePoint(tw->node(catched).toQPointF());
        }
        else if(cC == catcher::CatchedGrid)
        {
            p = globalMatrix().inverted().map(p);
            if(qFuzzyCompare(p.x(), static_cast<int>(p.x()) / 1))
                p.setX(static_cast<int>(p.x()) / 1);
            if(qFuzzyCompare(p.y(), static_cast<int>(p.y()) / 1))
                p.setY(static_cast<int>(p.y()) / 1);
            emit basePoint(p);
        }
        vS->setClipBoard(Colin::noRequest);
        return;
    }

    // no copy or paste is pending, do the normal actions

    if(e->button() != Qt::LeftButton && e->button() != Qt::RightButton)
        return;

    lastMousePosition = e->pos();
    lastMouseButtons = e->button();
    if(e->deviceType() == QInputDevice::DeviceType::TouchScreen)
        hold.start(QApplication::styleHints()->mousePressAndHoldInterval(), this);

    // right click: open the menus
    if(e->buttons().testFlag(Qt::RightButton))
    {
        openMenu(e->pos());
        return;
    }

    // left click: draw and move objects

    if((vS->toDraw() & Colin::drawBearing) == Colin::drawBearing)
    {
        addBearing(p);
        return;
    }
    switch(vS->toDraw())
    {
    case Colin::drawMove:
        setCursor(Qt::ClosedHandCursor);
        findMoveObject(p);
        return;
    case Colin::drawDoubleLoad:
        addDoubleLoad(p);
        return;
    case Colin::drawNode:
        addNode(p);
        return;
    case Colin::drawBeam:
        addBeam(p);
        return;
    case Colin::drawNLoad:
        addNLoad(p);
        return;
    case Colin::drawMoment:
        addNLoad(p);
        return;
    case Colin::drawILoad:
        addSLoad(p);
        return;
    case Colin::drawULoad:
        addSLoad(p);
        return;
    case Colin::drawDLoad:
        addSLoad(p);
        return;
    case Colin::drawTemp:
        addTemp(p);
        return;
    case Colin::drawZoomIn:
        zoomClick(p);
        return;
    case Colin::drawZoomOut:
        zoomClick(p);
        return;
    case Colin::drawJointN:
        addJoint(p);
        return;
    case Colin::drawJointQ:
        addJoint(p);
        return;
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
    int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);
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
                catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, movingObject == catcher::CatchedLoad || movingObject == catcher::CatchedTemp);
            p = globalMatrix().inverted().map(p);
            switch(movingObject)
            {
            case catcher::CatchedNothing:
                translate(e->pos() - lastMousePosition);
                break;
            case catcher::CatchedNode:
                fuzzyNull(&p);
                tw->moveNode(tw->lastObjectNode(), p);
                break;
            case catcher::CatchedLoad:
            case catcher::CatchedTemp:
                if(cC != catcher::CatchedNothing && tw->load(tw->lastObjectLoad()).at() != catched)
                    tw->setPos(tw->lastObjectLoad(), catched);
                break;
            case catcher::CatchedLoadHotSpot:
            {
                wgv_load l = tw->load(tw->lastObjectLoad());
                l.setP((tw->lastObjectClick() - p) / catcher::instance().loadScale());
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
    else if((a & Colin::drawBearing) == Colin::drawBearing ||
            (a & Colin::drawJoint) == Colin::drawJoint ||
            a == Colin::drawNLoad ||
            a == Colin::drawILoad ||
            a == Colin::drawULoad ||
            a == Colin::drawDLoad ||
            a == Colin::drawMoment ||
            a == Colin::drawTemp ||
            a == Colin::drawDoubleLoad)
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
    else if(a == Colin::drawSelec)
    {
        setCursor(QCursor(Qt::ArrowCursor));
    }
    else if(a == Colin::drawZoomIn)
    {
        setCursor(QCursor(colinIcons::instance().icon(Colin::drawZoomIn).pixmap(QSize(32, 32)), 22, 10));
    }
    else if(a == Colin::drawZoomOut)
    {
        setCursor(QCursor(colinIcons::instance().icon(Colin::drawZoomOut).pixmap(QSize(32, 32)), 22, 10));
    }
    else if((a & Colin::drawZoom) == Colin::drawZoom)
    {
        setCursor(QCursor(colinIcons::instance().icon(Colin::drawZoom).pixmap(QSize(32, 32)), 22, 10));
    }

    termoValueWidget::deleteInstance(); // also if the temperature is chosen again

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
    int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);
    if(cC != catcher::CatchedNothing)
        tw->setlastObjectClick(globalMatrix().inverted().map(p));
    movingObject = cC;
    tw->beginMove();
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
        tw->setlastObjectClick(tw->load(catched).hotSpot() + QPointF(tw->load(catched).Px(), tw->load(catched).Pz()) * catcher::instance().loadScale());
        colinIcons::instance().icon(tw->load(catched).typ()).paint(&painter, 64, 0, 32, 32);
        break;
    case catcher::CatchedTemp:
        tw->setlastObjectLoad(catched);
        colinIcons::instance().icon(tw->load(catched).typ()).paint(&painter, 64, 0, 32, 32);
        break;
    default:
        Q_ASSERT(true);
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
    return tw->addNode(wgv_node(pos.x(), pos.y()));
}

void viewport::addNode(QPointF p)
{
    int aditional = -1;
    catcher::CatchCases cC = catcher::CatchStdNode;
    const int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), &aditional);
    nodeAt(p, cC, catched, aditional);
}

void viewport::addBeam(QPointF p)
{
    int aditional = -1;
    catcher::CatchCases cC = catcher::CatchStdBeam;
    const int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), &aditional);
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
    tw->addBeam(wgv_beam(tw, first, second, LIB.currentMaterial(), LIB.currentProfile()));
    tw->endScript();
    tw->setlastObjectNode(second);
}

void viewport::addBearing(QPointF p)
{
    catcher::CatchCases cC = catcher::CatchStdBearing;
    const int i = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);

    if(i != -1)
    {
        wgv_node n = tw->node(i);
        n.setBearing(wgv_bearing(vS->toDraw()));
        tw->editNode(i, n);
    }
}

void viewport::addNLoad(QPointF p)
{
    if(tw->lastObjectNode() < 0)
    {
        catcher::CatchCases cC = catcher::CatchStdLoad;
        const int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);
        if(cC == catcher::CatchedNode || cC == catcher::CatchedBeam || cC == catcher::CatchedMiddle)
        {
            tw->setlastObjectNode(nodeAt(p, cC, catched));
            tw->setlastObjectClick(tw->node(tw->lastObjectNode()).toQPointF());
        }
    }
    else
    {
        catcher::CatchCases cC = catcher::CatchedOrthoGlob | catcher::CatchedGrid;
        catcher::instance().doYourWork(&p, &cC, globalMatrix());
        addDrawnLoad(p);
    }
}

void viewport::addSLoad(QPointF p)
{
    if(tw->lastObjectBeam() < 0)
    {
        catcher::CatchCases cC = catcher::CatchedBeam;
        tw->setlastObjectBeam(catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true));
        tw->setlastObjectClick(globalMatrix().inverted().map(p));
    }
    else
    {
        catcher::CatchCases cC = catcher::CatchCases(catcher::CatchStdSLoad) & ~catcher::CatchedBeam;
        catcher::instance().doYourWork(&p, &cC, globalMatrix());
        addDrawnLoad(p);
    }
}

void viewport::addTemp(QPointF p)
{
    catcher::CatchCases cC = catcher::CatchStdSLoad;
    int nextObject = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);
    if(cC == catcher::CatchedBeam)
    {
        tw->setlastObjectBeam(nextObject);
        termoValueWidget *termo = new termoValueWidget(this);
        termo->show();
        termo->move(globalMatrix().map(
                                      tw->beam(tw->lastObjectBeam()).leftNode().toQPointF() / 2 +
                                      tw->beam(tw->lastObjectBeam()).rightNode().toQPointF() / 2)
                        .toPoint() -
                    QPoint(25, 120));
        connect(termo, SIGNAL(chosen(double,int)),
                              this, SLOT(newTemp(double,int)));
    }
}

void viewport::addJoint(QPointF p)
{
    int joint = wgv_beam::Nl;
    if(vS->toDraw() == Colin::drawJointQ)
        joint = wgv_beam::Ql;
    if(vS->toDraw() == Colin::drawJointM)
        joint = wgv_beam::Ml;

    catcher::CatchCases cC = catcher::CatchStdJoint;
    int right = 0; // end of the beam
    const int catched = catcher::instance().doYourWork(&p, &cC, globalMatrix(), &right, true);
    if(cC == catcher::CatchedBeamEnd)
    {
        tw->setJoint(catched, joint + 3 * right, true);
    }
    else if(cC == catcher::CatchedMiddle || cC == catcher::CatchedBeam)
    {
        tw->beginScript(tr("added hinge on beam"));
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
        int beamNr = catcher::instance().doYourWork(&p, &cC, globalMatrix(), &position, true);
        if(cC == catcher::CatchedBeamEnd)
        {
            tw->setlastObjectBeam(beamNr);
            tw->setlastObjectNode((position == 0) ? tw->beam(beamNr).leftNodeI() : tw->beam(beamNr).rightNodeI());
            tw->setlastObjectClick(tw->node(tw->lastObjectNode()).toQPointF());
        }
    }
    else
    {
        addDrawnLoad(p);
    }
}

// Ctrl or Shift: objects are added to the selection
static bool keepsSelection()
{
    return QApplication::keyboardModifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
}

void viewport::selectNearest(QPointF p)
{
    catcher::CatchCases cC = visibleOnly(catcher::CatchStdSelect);
    int toSelect = catcher::instance().doYourWork(&p, &cC, globalMatrix(), 0, true);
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
        if(tw->node(toSelect).hasbearing())
            tw->selectBearing(toSelect, true);
        break;
    case catcher::CatchedBeam:
        tw->selectBeam(toSelect, true);
        break;
    case catcher::CatchedLoad:
        tw->selectLoad(toSelect, true);
        break;
    case catcher::CatchedTemp:
        tw->selectLoad(toSelect, true);
        break;
    default:
        break;
    }
}

void viewport::selectRect(const QRect &r)
{
    tw->selectRect(globalMatrix().inverted().mapRect(QRectF(r)), keepsSelection());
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

void viewport::newTemp(double val, int type)
{
    if(tw->lastObjectBeam() < 0) // undo has removed the beam
        return;

    wgv_load temp;
    if(type == 1)
    {
        temp.setPx(val);
        temp.setTyp(wgv_load::tempChange);
    }
    else
    {
        temp.setPz(val);
        temp.setTyp(wgv_load::tempDiffrence);
    }
    temp.setBeam(tw->lastObjectBeam());
    temp.setSet(tw->currentBLS());
    tw->addLoad(temp);
    tw->setlastObjectBeam(-1);
}
