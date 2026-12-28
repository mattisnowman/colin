// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "catcher.h"

#include "gridlines.h"
#include "structpainter.h"
#include "viewportsettings.h"

// moves the length in pixels to the nearest line of the grid if it is in the range
static bool gridCatch(double *length, double zoom, const int &range)
{
    if(!(zoom > 0) || !qIsFinite(zoom)) // there is no grid with 0, inf and nan
        return false;
    const double distance = std::remainder(*length, gridLines::cell(zoom) * zoom);
    if(fabs(distance) >= range)
        return false;
    *length -= distance;
    return true;
}

static bool gridCatch(QPointF *point, const QTransform &t, const int &range)
{
    const QPointF origin(t.dx(), t.dy());
    QPointF p = *point - origin;
    if(!gridCatch(&p.rx(), t.m11(), range) || !gridCatch(&p.ry(), t.m11(), range))
        return false;
    *point = p + origin;
    return true;
}

catcher::catcher()
{
    readSettings();

    allOff = false;
}

void catcher::setCatchRange(const int &r)
{
    catchRange_ = r;
}

const int &catcher::catchRange() const
{
    return catchRange_;
}

catcher::CatchCases catcher::CasesForAction(const Colin::Action &a) const
{
    if((a & Colin::drawSupport) == Colin::drawSupport)
        return catcher::CatchStdSupport;

    if((a & Colin::drawJoint) == Colin::drawJoint)
        return catcher::CatchStdJoint;

    if(Colin::testForNLoad(a))
        return catcher::CatchStdLoad;

    if(Colin::testForBLoad(a) || a == Colin::drawTemp)
        return catcher::CatchStdSLoad;

    if(a == Colin::drawNode)
        return catcher::CatchStdNode;

    if(a == Colin::drawBeam)
        return catcher::CatchStdBeam;

    if(a == Colin::drawMove)
        return catcher::CatchStdMove;

    if(a == Colin::drawSelec)
        return catcher::CatchStdSelect;

    if(Colin::testForDoubleLoad(a))
        return catcher::CatchStdDLoad;

    return catcher::CatchedNothing;
}

int catcher::doYourWork(const Structure &tw, QPointF *mouse, CatchCases *c,
                        const QTransform &t, int *adi, bool ignoreOff)
{
    if(!ignoreOff)
    {
        if(allOff)
        {
            *c = catcher::CatchedNothing;
            return -1;
        }
        *c = (*c & isOn);
    }
    if(*c == catcher::CatchedNothing)
    {
        *c = catcher::CatchedNothing;
        return -1;
    }
    int i;

    // nodes
    if((*c & CatchedNode) == CatchedNode)
    {
        i = tw.nearestNode(t.inverted().map(*mouse), catchRange_ / t.m11());
        if(i > -1)
        {
            *c = CatchedNode;
            *mouse = QPointF(t.map(tw.node(i).toQPointF()));
            return i;
        }
    }

    // crossing beams
    if(c->testFlag(CatchedCrossing))
    {
        int i,
            j;
        QPointF crossing;
        tw.crossingBeams(t.inverted().map(*mouse), catchRange_ / t.m11(), &i, &j, &crossing);
        if(i > -1)
        {
            *mouse = t.map(crossing);
            *c = CatchedCrossing;

            Q_ASSERT(adi != NULL);

            *adi = j;
            return i;
        }
    }

    // load hotspot
    if((*c & CatchedLoadHotSpot) == CatchedLoadHotSpot)
    {
        for(int m = 0; m < tw.load_n(); m++)
        {
            if(tw.load(m).shape().isEmpty()) // only forces have one
                continue;
            const QPointF hotSpot = t.map(tw.load(m).hotSpot());
            if((hotSpot - *mouse).manhattanLength() < catchRange_)
            {
                *mouse = hotSpot;
                *c = CatchedLoadHotSpot;
                return m;
            }
        }
    }

    // end of beams (for joints)
    if((*c & CatchedBeamEnd) == CatchedBeamEnd)
    {
        Q_ASSERT(adi != NULL);
        i = tw.nearestNode(t.inverted().map(*mouse), catchRange_ / t.m11() * 2);
        if(i > -1)
        {
            double angle = atan2(t.inverted().map(*mouse).y() - tw.node(i).toQPointF().y(),
                                 t.inverted().map(*mouse).x() - tw.node(i).toQPointF().x());
            double dangle = M_PI * 2;
            int nearestbeamend = -1;
            bool left = true;
            const auto compare = [&](const int &beam, const bool &isLeft)
            {
                const double beamangle = tw.beam(beam).angle() + (isLeft ? 0 : M_PI);
                const double difference = fabs(std::remainder(beamangle - angle, 2 * M_PI));
                if(difference < dangle)
                {
                    dangle = difference;
                    nearestbeamend = beam;
                    left = isLeft;
                }
            };
            for(int j = 0; j < tw.beam_n(); j++)
            {
                if(tw.beam(j).leftNodeI() == i)
                    compare(j, true);
                if(tw.beam(j).rightNodeI() == i)
                    compare(j, false);
            }
            if(nearestbeamend > -1)
            {
                *c = CatchedBeamEnd;
                if(left)
                    *adi = 0;
                else
                    *adi = 1;
                return nearestbeamend;
            }
        }
    }

    // beams and middle of beams
    if((*c & CatchedBeam) == CatchedBeam ||
       (*c & CatchedMiddle) == CatchedMiddle)
    {
        QPointF n;
        i = tw.nearestBeam(t.inverted().map(*mouse), catchRange_ / t.m11(), &n);
        if(i > -1)
        {
            if((*c & CatchedMiddle) == CatchedMiddle)
            {
                QPointF middle = t.map(tw.beam(i).middleP());
                if((middle - *mouse).manhattanLength() < catchRange_)
                {
                    *mouse = middle;
                    *c = CatchedMiddle;
                    return i;
                }
            }
            if((*c & CatchedBeam) == CatchedBeam)
            {
                *mouse = t.map(n);
                *c = CatchedBeam;
                return i;
            }
        }
    }

    // grid
    if((*c & CatchedGrid) == CatchedGrid)
    {
        const Colin::Action a = viewPortSettings::instance().toDraw();
        if(!Colin::testForLoad(a) && !(a == Colin::drawMove && tw.lastObjectLoad() > -1))
        {
            if(gridCatch(mouse, t, catchRange_))
            {
                *c = CatchedGrid;
                return 1;
            }
        }
    }

    // temperature loads
    if((*c & CatchedTemp) == CatchedTemp)
    {
        for(i = 0; i < tw.load_n(); i++)
        {
            if(!tw.load(i).isTemperature())
                continue;
            QLineF line = tw.beam(tw.load(i).at()).toQLineF();
            line = t.map(line);
            QRect boundingRect((line.p1() / 2 + line.p2() / 2).toPoint() - QPoint(20, 100), QSize(40, 100));
            if(boundingRect.contains(mouse->x(), mouse->y()))
            {
                *c = CatchedTemp;
                return i;
            }
        }
    }

    // loads
    if((*c & CatchedLoad) == CatchedLoad)
    {
        for(i = 0; i < tw.load_n(); i++)
        {
            const Load &l = tw.load(i);
            if(l.isTemperature() || !l.shape().isEmpty()) // see nearestLoad()
                continue;
            const QPointF node = l.isOnBeam() ? QPointF() : tw.node(l.at()).toQPointF();
            const QLineF line = l.isOnBeam() ? tw.beam(l.at()).toQLineF() : QLineF(node, node);
            const double scale = l.has(Load::Phi) ? arcScale(tw, l.isDisplacement(), t.m11()) : tw.scaleP() * t.m11();
            for(const QPolygonF &arrow : structPainter::blockArrows(l, t.map(line), scale))
                if(arrow.containsPoint(*mouse, Qt::OddEvenFill))
                {
                    *c = CatchedLoad;
                    return i;
                }
        }
        i = tw.nearestLoad(t.inverted().map(*mouse), catchRange_ / t.m11());
        if(i > -1)
        {
            *c = CatchedLoad;
            return i;
        }
    }

    // the second point of a beam or load
    const Colin::Action a = viewPortSettings::instance().toDraw();
    const bool fromNode = tw.lastObjectNode() > -1 && (a == Colin::drawBeam || a == Colin::drawNLoad || a == Colin::drawDisplacement);
    const bool fromClick = (tw.lastObjectBeam() > -1 && (Colin::testForBLoad(a) || a == Colin::drawDoubleLoad)) ||
                           (tw.lastObjectLoad() > -1 && a == Colin::drawMove);
    if(fromNode || fromClick)
    {
        const QPointF start = t.map(fromNode ? tw.node(tw.lastObjectNode()).toQPointF() : tw.lastObjectClick());
        const double scale = a == Colin::drawBeam ? t.m11() : t.m11() * fabs(loadScale(tw));
        i = orthoCatch(tw, scale, start, mouse, c);
        if(i > -1)
            return i;

        // the grid of a load has round values and begins at its start, the one of a double load is turned like its beam
        const double angle = a == Colin::drawDoubleLoad ? tw.beam(tw.lastObjectBeam()).angle() : 0;
        const QTransform axes = QTransform::fromTranslate(start.x(), start.y()).rotateRadians(angle);
        QPointF p = axes.inverted().map(*mouse);
        if(a != Colin::drawBeam && c->testFlag(CatchedGrid) && gridCatch(&p, QTransform::fromScale(scale, scale), catchRange_))
        {
            *mouse = axes.map(p);
            *c = CatchedGrid;
            return 1;
        }
    }

    // only the length of the way counts for a moment, a rotation is round in its unit
    const bool isRotation = a == Colin::drawRotation;
    if((a == Colin::drawMoment || a == Colin::drawDoubleMoment || isRotation) && tw.lastObjectNode() > -1 && c->testFlag(CatchedGrid))
    {
        QLineF way(t.map(tw.lastObjectClick()), *mouse);
        double length = way.length();
        if(gridCatch(&length, arcScale(tw, isRotation, t.m11()) * (isRotation ? 1 / unitSettings::instance().rotation().factor : 1), catchRange_))
        {
            way.setLength(length);
            *mouse = way.p2();
            *c = CatchedGrid;
            return 1;
        }
    }

    *c = CatchedNothing;
    return -1;
}

double catcher::arcScale(const Structure &tw, bool isRotation, const double &zoom)
{
    return isRotation ? structPainter::rotationScale(tw.scaleU()) : tw.scaleM() * zoom;
}

double catcher::loadScale(const Structure &tw) const
{
    const Colin::Action a = viewPortSettings::instance().toDraw();
    const bool moved = a == Colin::drawMove;
    if(moved ? tw.load(tw.lastObjectLoad()).isDisplacement() : a == Colin::drawDisplacement)
        return -tw.scaleU();
    if(moved ? tw.load(tw.lastObjectLoad()).isDistributed() : Colin::testForBLoad(a))
        return tw.scaleLineLoad();
    return tw.scaleP();
}

int catcher::orthoCatch(const Structure &tw, const double &scale, const QPointF &oldPos, QPointF *newPos, CatchCases *c)
{
    if(allOff)
        return -1;

    bool testForGrid(c->testFlag(CatchedGrid));

    if(c->testFlag(catcher::CatchedOrthoGlob))
    {
        const QPointF d = *newPos - oldPos;
        const bool vertical = fabs(d.x()) < catchRange_;
        if(vertical || fabs(d.y()) < catchRange_)
        {
            double length = vertical ? d.y() : d.x();
            if(testForGrid)
                gridCatch(&length, scale, catchRange_);
            *newPos = oldPos + (vertical ? QPointF(0, length) : QPointF(length, 0));
            *c = catcher::CatchedOrthoGlob;
            return 1;
        }
    }
    if(c->testFlag(catcher::CatchedOrthoLokal))
    {
        // snaps to the direction of a beam and to the one across it
        const auto snapsTo = [&](const int &beam)
        {
            const QLineF line(oldPos, *newPos);
            const double angle = atan2(line.dy(), line.dx());
            const double difference = std::remainder(angle - tw.beam(beam).angle(), M_PI / 2);
            double length = line.length();
            if(fabs(difference) >= atan2(catchRange_, length))
                return false;
            if(testForGrid)
                gridCatch(&length, scale, catchRange_);
            *newPos = oldPos + QPointF(cos(angle - difference), sin(angle - difference)) * length;
            *c = catcher::CatchedOrthoLokal;
            return true;
        };

        const Colin::Action toDraw = viewPortSettings::instance().toDraw();
        if(toDraw == Colin::drawBeam)
        {
            const int node = tw.lastObjectNode();
            for(int i = 0; i < tw.beam_n(); i++)
            {
                if((tw.beam(i).leftNodeI() == node || tw.beam(i).rightNodeI() == node) && snapsTo(i))
                    return i;
            }
        }
        else if(toDraw != Colin::drawNLoad && tw.lastObjectBeam() > -1 && snapsTo(tw.lastObjectBeam()))
            return tw.lastObjectBeam();
    }
    return -1;
}

void catcher::readSettings()
{
    QSettings settings("clazzes.org", "Colin");

    catchRange_ = settings.value("catch/catchRange", 15).toInt();

    isOn = static_cast<CatchCases>(settings.value("catch/on", catcher::CatchPreSettings).toUInt());
}

void catcher::saveSettings()
{
    QSettings settings("clazzes.org", "Colin");

    settings.setValue("catch/catchRange", catchRange_);

    settings.setValue("catch/on", static_cast<int>(isOn));
}
