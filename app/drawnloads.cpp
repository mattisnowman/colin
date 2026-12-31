// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawnstructure.h"

#include <QtMath>

#include "loadshapes.h"
#include "unitsettings.h"

const double hotSpotRadius = 4;

/* What does not act in the shown combinations is faded */
struct loadColors
{
    bool isFaded;
    QColor load;
    QColor of(const QColor &c, int alpha = 255) const { return faded(c, isFaded ? alpha * 0.3 : alpha); }
};

// seen from its node or beam
static void addArrows(shapeLayers *d, const QPainterPath &area, const QPainterPath &lines, const Load &l, const loadColors &c)
{
    if(l.isSelected())
        (*d)[LoadHalos].addLine(area, haloWidth, c.of(halo(), halo().alpha()));
    (*d)[Loads].addFill(area, c.of(c.load, 45));
    (*d)[Loads].addLine(lines, lineWidth, c.of(c.load));
}

// thin arrows show where a support goes
static void addDisplacement(shapeLayers *d, const shownStructure &s, const Load &l, const QPointF &place, const loadColors &c)
{
    const QPointF way = QPointF(l.Px(), l.Pz()) * s.tw.scaleU() * s.zoom();
    const double length = hypot(way.x(), way.y());
    if(length == 0)
    {
        const double angle = arcAngle(l.M() * rotationScale(s.tw.scaleU())), start = 90 - angle / 2;
        if(l.isSelected())
            (*d)[LoadHalos].addLine(arc(place, momentRadius, start, angle), haloWidth, c.of(halo(), halo().alpha()));
        addArcArrow(&(*d)[Loads], place, momentRadius, start, angle, lineWidth, c.of(c.load));
        return;
    }
    if(l.isSelected())
        (*d)[LoadHalos].addLine(straight(place, place + way), haloWidth, c.of(halo(), halo().alpha()));
    if(length > hotSpotRadius) // otherwise only its hot spot is seen
        (*d)[Loads].addArrow(place, place + way * (1 - hotSpotRadius / length), lineWidth, c.of(c.load), qMin(arrowHead, length - hotSpotRadius));
}

// a tube with a bulb around the origin
static QPainterPath thermometer(double radius, double width, double height)
{
    const double neck = qRadiansToDegrees(asin(width / 2 / radius));
    QPainterPath path(QPointF(width / 2, -sqrt(radius * radius - width * width / 4)));
    path.arcTo(QRectF(-radius, -radius, 2 * radius, 2 * radius), 90 - neck, 2 * neck - 360);
    path.arcTo(QRectF(-width / 2, -height, width, width), 180, -180);
    path.closeSubpath();
    return path;
}

static void addTemperature(shapeLayers *d, const Load &l, const QLineF &beam, const loadColors &c)
{
    const QColor hot(224, 72, 62), cold(59, 130, 246);
    const bool isChange = l.typ() == Load::tempChange; // or a difference
    const double value = isChange ? l.Px() : l.Pz();
    const QColor below = isChange && value <= 0 ? cold : hot, above = isChange ? below : cold;
    shapeList *loads = &(*d)[Loads];
    for(const auto &[side, color] : {std::pair(16, below), std::pair(-16, above)})
    {
        const QPointF out = beamAxes(beam).across * side;
        QCanvasLinearGradient gradient(beam.p1(), beam.p1() + out);
        gradient.setStartColor(c.of(color, 130));
        gradient.setEndColor(c.of(color, 0));
        loads->addGradient({beam.p1(), beam.p2(), beam.p2() + out, beam.p1() + out}, gradient);
    }
    if(beam.length() < 100) // no room for the thermometer
        return;

    const QPointF bulb = beam.center() - QPointF(0, 19);
    const double level = value < 0 ? 29 : 57; // the place of 0 is at a quarter below it, or above it
    const QColor ink = c.of(color(Colin::C_Beam)), background = color(Colin::C_Background);
    const QPainterPath glass = thermometer(15, 14.5, 78).translated(bulb);
    loads->addFill(glass, c.of(background));
    loads->addFill(thermometer(12, 8.5, level).translated(bulb), c.of(value > 0 ? hot : cold));
    loads->addLine(glass, lineWidth, l.isSelected() ? c.of(color(Colin::C_Selection)) : ink);
    loads->addLine(straight(bulb + QPointF(-7, -level), bulb + QPointF(-4, -level)), thinWidth, ink);
    loads->addLabel(bulb + QPointF(8, -level), {1, 0}, unitSettings::instance().shortText(value), ink, background);
}

void addLoad(shapeLayers *d, const shownStructure &s, const Load &l)
{
    const loadColors c = {!s.tw.actsInActiveCombination(l), l.set() >= 0 ? s.tw.loadSet(l.set()).color() : color(Colin::C_Load1)};
    const QLineF beam = l.isOnBeam() ? s.toPixels.map(s.tw.beam(l.at()).toQLineF()) : QLineF();
    const QPointF place = l.isOnBeam() ? (l.isLeft() ? beam.p1() : beam.p2()) : s.toPixels.map(s.tw.node(l.at()).toQPointF());
    if(l.isDistributed())
    {
        const lineLoadShape shape(s.toPixels.map(l.shape()));
        addArrows(d, shape.area, shape.lines, l, c);
    }
    else if(l.isTemperature())
        addTemperature(d, l, beam, c);
    else if(l.isDisplacement())
        addDisplacement(d, s, l, place, c);
    else
    {
        const QPainterPath arrows = blockArrows(l, -beam.angle(), (l.has(Load::Phi) ? s.tw.scaleM() : s.tw.scaleP()) * s.zoom()).translated(place);
        addArrows(d, arrows, arrows, l, c);
    }
    if(l.shape().isEmpty())
        return;
    // the handle to edit it with the mouse
    const QPointF hotSpot = s.toPixels.map(l.hotSpot());
    (*d)[HotSpots].addDot(hotSpot, hotSpotRadius + lineWidth / 2, c.of(c.load));
    (*d)[HotSpots].addDot(hotSpot, hotSpotRadius - lineWidth / 2, c.of(color(Colin::C_Load2)));
}
