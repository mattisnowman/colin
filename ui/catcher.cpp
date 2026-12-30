// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "catcher.h"

#include "drawing.h"
#include "structpainter.h"
#include "viewportsettings.h"

// moves the length in pixels to the nearest line of the grid if it is in the range
static bool gridCatch(double *length, double zoom, const int &range)
{
    if(!(zoom > 0) || !qIsFinite(zoom)) // there is no grid with 0, inf and nan
        return false;
    const double distance = std::remainder(*length, drawing::cell(zoom) * zoom);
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

namespace
{
    // looks for one kind of object near the mouse. Nothing is found if Catch::what is not set
    class search
    {
    public:
        using Catch = catcher::Catch;

        search(const Structure &tw, const startedObject &started, const QPointF &mouse, const catcher::CatchCases &cases, const QTransform &t, const int &range) :
            tw(tw), started(started), mouse(mouse), cases(cases), t(t), range(range), pos(t.inverted().map(mouse)), distance(range / t.m11())
        {
        }

        Catch node() const
        {
            const int i = tw.nearestNode(pos, distance);
            if(i < 0)
                return {};
            return {catcher::CatchedNode, t.map(tw.node(i).toQPointF()), i};
        }

        Catch crossing() const
        {
            int first, second;
            QPointF p;
            tw.crossingBeams(pos, distance, &first, &second, &p);
            if(first < 0)
                return {};
            return {catcher::CatchedCrossing, t.map(p), first, second};
        }

        Catch hotSpot() const
        {
            for(int i = 0; i < tw.load_n(); i++)
            {
                if(tw.load(i).shape().isEmpty()) // only forces have one
                    continue;
                const QPointF p = t.map(tw.load(i).hotSpot());
                if((p - mouse).manhattanLength() < range)
                    return {catcher::CatchedLoadHotSpot, p, i};
            }
            return {};
        }

        // at the nearest node, the beam in the direction of the mouse
        Catch beamEnd() const
        {
            const int node = tw.nearestNode(pos, 2 * distance);
            if(node < 0)
                return {};
            const QPointF d = pos - tw.node(node).toQPointF();
            const double angle = atan2(d.y(), d.x());
            double smallest = 2 * M_PI;
            Catch c;
            const auto compare = [&](const int &beam, const bool &isRight)
            {
                const double beamAngle = tw.beam(beam).angle() + (isRight ? M_PI : 0);
                const double difference = fabs(std::remainder(beamAngle - angle, 2 * M_PI));
                if(difference < smallest)
                {
                    smallest = difference;
                    c = {catcher::CatchedBeamEnd, mouse, beam, -1, isRight};
                }
            };
            for(int i = 0; i < tw.beam_n(); i++)
            {
                if(tw.beam(i).leftNodeI() == node)
                    compare(i, false);
                if(tw.beam(i).rightNodeI() == node)
                    compare(i, true);
            }
            return c;
        }

        Catch middle() const
        {
            const int i = tw.nearestBeam(pos, distance);
            if(i < 0)
                return {};
            const QPointF p = t.map(tw.beam(i).middleP());
            if((p - mouse).manhattanLength() >= range)
                return {};
            return {catcher::CatchedMiddle, p, i};
        }

        Catch beam() const
        {
            QPointF p;
            const int i = tw.nearestBeam(pos, distance, &p);
            if(i < 0)
                return {};
            return {catcher::CatchedBeam, t.map(p), i};
        }

        // loads have their own one, see loadGrid()
        Catch grid() const
        {
            QPointF p = mouse;
            if(Colin::testForLoad(tool) || movesLoad() || !gridCatch(&p, t, range))
                return {};
            return {catcher::CatchedGrid, p};
        }

        Catch temperature() const
        {
            for(int i = 0; i < tw.load_n(); i++)
            {
                if(!tw.load(i).isTemperature())
                    continue;
                const QLineF line = t.map(tw.beam(tw.load(i).at()).toQLineF());
                const QRect symbol((line.p1() / 2 + line.p2() / 2).toPoint() - QPoint(20, 100), QSize(40, 100));
                if(symbol.contains(mouse.x(), mouse.y()))
                    return {catcher::CatchedTemp, mouse, i};
            }
            return {};
        }

        Catch load() const
        {
            for(int i = 0; i < tw.load_n(); i++)
            {
                const Load &l = tw.load(i);
                if(l.isTemperature() || !l.shape().isEmpty()) // see nearestLoad()
                    continue;
                const QPointF node = l.isOnBeam() ? QPointF() : tw.node(l.at()).toQPointF();
                const QLineF line = l.isOnBeam() ? tw.beam(l.at()).toQLineF() : QLineF(node, node);
                const double scale = l.has(Load::Phi) ? catcher::arcScale(tw, l.isDisplacement(), t.m11()) : tw.scaleP() * t.m11();
                for(const QPolygonF &arrow : structPainter::blockArrows(l, t.map(line), scale))
                    if(arrow.containsPoint(mouse, Qt::OddEvenFill))
                        return {catcher::CatchedLoad, mouse, i};
            }
            const int i = tw.nearestLoad(pos, distance);
            if(i < 0)
                return {};
            return {catcher::CatchedLoad, mouse, i};
        }

        Catch orthogonal() const
        {
            if(!hasStart())
                return {};
            const QPointF d = mouse - start();
            const bool vertical = fabs(d.x()) < range;
            if(!vertical && fabs(d.y()) >= range)
                return {};
            const double length = onGrid(vertical ? d.y() : d.x());
            return {catcher::CatchedOrthoGlob, start() + (vertical ? QPointF(0, length) : QPointF(length, 0))};
        }

        Catch orthogonalToBeam() const
        {
            if(!hasStart() || tool == Colin::drawNLoad)
                return {};
            if(tool != Colin::drawBeam)
            {
                if(started.beam() < 0)
                    return {};
                return orthogonalTo(tw.beam(started.beam()));
            }
            const int node = started.node();
            for(int i = 0; i < tw.beam_n(); i++)
            {
                if(tw.beam(i).leftNodeI() != node && tw.beam(i).rightNodeI() != node)
                    continue;
                const Catch c = orthogonalTo(tw.beam(i));
                if(c.what != catcher::CatchedNothing)
                    return c;
            }
            return {};
        }

        // has round values and begins at the start of the load, the one of a double load is turned like its beam
        Catch loadGrid() const
        {
            if(!hasStart() || tool == Colin::drawBeam)
                return {};
            const double angle = tool == Colin::drawDoubleLoad ? tw.beam(started.beam()).angle() : 0;
            const QTransform axes = QTransform::fromTranslate(start().x(), start().y()).rotateRadians(angle);
            QPointF p = axes.inverted().map(mouse);
            if(!gridCatch(&p, QTransform::fromScale(scale(), scale()), range))
                return {};
            return {catcher::CatchedGrid, axes.map(p)};
        }

        // only the length of the way counts for a moment, a rotation is round in its unit
        Catch momentGrid() const
        {
            const bool isRotation = tool == Colin::drawRotation;
            if((tool != Colin::drawMoment && tool != Colin::drawDoubleMoment && !isRotation) || started.node() < 0)
                return {};
            QLineF way(t.map(started.start()), mouse);
            double length = way.length();
            if(!gridCatch(&length, catcher::arcScale(tw, isRotation, t.m11()) * (isRotation ? 1 / unitSettings::instance().rotation().factor : 1), range))
                return {};
            way.setLength(length);
            return {catcher::CatchedGrid, way.p2()};
        }

    private:
        bool movesLoad() const { return tool == Colin::drawMove && started.load() > -1; }

        // of a beam or a force, there is one after the first click
        bool startsAtNode() const
        {
            return started.node() > -1 && (tool == Colin::drawBeam || tool == Colin::drawNLoad || tool == Colin::drawDisplacement);
        }
        bool hasStart() const
        {
            return startsAtNode() || movesLoad() ||
                   (started.beam() > -1 && (Colin::testForBLoad(tool) || tool == Colin::drawDoubleLoad));
        }
        QPointF start() const { return t.map(startsAtNode() ? tw.node(started.node()).toQPointF() : started.start()); }
        // pixels for 1 m of a beam or for 1 N
        double scale() const { return tool == Colin::drawBeam ? t.m11() : t.m11() * fabs(catcher::loadScale(tw, started)); }

        double onGrid(double length) const
        {
            if(cases.testFlag(catcher::CatchedGrid))
                gridCatch(&length, scale(), range);
            return length;
        }

        // in the direction of the beam or across it
        Catch orthogonalTo(const Beam &b) const
        {
            const QLineF line(start(), mouse);
            const double angle = atan2(line.dy(), line.dx());
            const double difference = std::remainder(angle - b.angle(), M_PI / 2);
            if(fabs(difference) >= atan2(range, line.length()))
                return {};
            const double direction = angle - difference;
            return {catcher::CatchedOrthoLokal, start() + QPointF(cos(direction), sin(direction)) * onGrid(line.length())};
        }

        const Structure &tw;
        const startedObject &started;
        const QPointF mouse;
        const catcher::CatchCases cases;
        const QTransform &t;
        const int range;       // pixels
        const QPointF pos;     // of the mouse in meters
        const double distance; // the range in meters
        const Colin::Action tool = viewPortSettings::instance().toDraw();
    };
} // namespace

catcher::Catch catcher::catchAt(const Structure &tw, const startedObject &started, const QPointF &mouse, CatchCases cases, const QTransform &t, bool ignoreOff) const
{
    // the first one that finds something counts
    static const struct
    {
        CatchCase what;
        Catch (search::*find)() const;
    } order[] = {{CatchedNode, &search::node},
                 {CatchedCrossing, &search::crossing},
                 {CatchedLoadHotSpot, &search::hotSpot},
                 {CatchedBeamEnd, &search::beamEnd},
                 {CatchedMiddle, &search::middle},
                 {CatchedBeam, &search::beam},
                 {CatchedGrid, &search::grid},
                 {CatchedTemp, &search::temperature},
                 {CatchedLoad, &search::load},
                 {CatchedOrthoGlob, &search::orthogonal},
                 {CatchedOrthoLokal, &search::orthogonalToBeam},
                 {CatchedGrid, &search::loadGrid},
                 {CatchedGrid, &search::momentGrid}};

    if(!ignoreOff)
        cases = allOff ? CatchCases() : cases & isOn;
    const search nearMouse(tw, started, mouse, cases, t, catchRange_);
    for(const auto &[what, find] : order)
    {
        if(!cases.testFlag(what))
            continue;
        const Catch c = (nearMouse.*find)();
        if(c.what != CatchedNothing)
            return c;
    }
    return {CatchedNothing, mouse};
}

double catcher::arcScale(const Structure &tw, bool isRotation, const double &zoom)
{
    return isRotation ? structPainter::rotationScale(tw.scaleU()) : tw.scaleM() * zoom;
}

double catcher::loadScale(const Structure &tw, const startedObject &started)
{
    const Colin::Action a = viewPortSettings::instance().toDraw();
    const bool moved = a == Colin::drawMove;
    if(moved ? tw.load(started.load()).isDisplacement() : a == Colin::drawDisplacement)
        return -tw.scaleU();
    if(moved ? tw.load(started.load()).isDistributed() : Colin::testForBLoad(a))
        return tw.scaleLineLoad();
    return tw.scaleP();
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
