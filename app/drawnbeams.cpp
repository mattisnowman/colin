// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawnstructure.h"

#include "loadshapes.h"

// joints, from the end of the beam to the right

enum jointForm
{
    Fixed,
    Free,
    Spring
};

struct jointSymbol
{
    QPainterPath gap, line;
    double length = 0; // the beam starts behind it
};

static void addZigzag(QPainterPath *path, const QPointF &from, const QPointF &to, double width)
{
    const int peaks = 4;
    const QPointF d = (to - from) / peaks, side = QPointF(-d.y(), d.x()) * width / hypot(d.x(), d.y());
    path->moveTo(from);
    for(int i = 0; i < peaks; i++)
        path->lineTo(from + d * (i + 0.5) + (i % 2 ? side : -side));
    path->lineTo(to);
}

static jointSymbol symbol(const Beam &b, Beam::position end)
{
    const auto form = [&](int i)
    { return b.spring(end + i) ? Spring : b.joint(end + i) ? Free
                                                           : Fixed; };
    const jointForm along = form(0), across = form(1), rotation = form(2);
    jointSymbol s;
    if(along == Fixed && across == Fixed && rotation == Fixed)
        return s;
    double x = nodeRadius + lineWidth; // next to the node
    if(rotation != Fixed)
    {
        const double radius = 5, middle = x + radius;
        s.gap.addEllipse(QPointF(middle, 0), radius, radius);
        s.line.addPath(s.gap);
        if(rotation == Spring)
        {
            const QRectF square(middle - radius - 4, -radius - 4, 2 * radius + 8, 2 * radius + 8);
            s.line.arcMoveTo(square, 0);
            s.line.arcTo(square, 0, 180);
        }
        x += 2 * radius;
    }
    if(across == Spring)
    {
        const double w = 12, h = 10;
        s.line.addPolygon(QPolygonF({{x, 0}, {x, h}, {x + w / 2, h}}));
        addZigzag(&s.line, {x + w / 2, h}, {x + w / 2, -h}, w / 2 - 2);
        s.line.addPolygon(QPolygonF({{x + w / 2, -h}, {x + w, -h}, {x + w, 0}}));
        x += w;
    }
    else if(across == Free)
    {
        const double w = 5, h = 8;
        for(const double &at : {x, x + w})
        {
            s.line.moveTo(at, -h);
            s.line.lineTo(at, h);
        }
        x += w;
    }
    if(along == Spring)
    {
        addZigzag(&s.line, {x, 0}, {x + 16, 0}, 6);
        x += 16;
    }
    else if(along == Free)
    {
        // the beam slides in a sleeve
        const double w = 12, h = 5;
        s.line.addPolygon(QPolygonF({{x + w, -h}, {x, -h}, {x, h}, {x + w, h}}));
        x += 4;
    }
    s.length = x;
    return s;
}

// at this end of a beam, the line goes from there into the beam. Returns the pixels that they need
static double addJoints(shapeList *d, const shownStructure &s, const Beam &b, Beam::position end, const QLineF &line, const QColor &c)
{
    if(!s.elements.testFlag(Colin::joint))
        return 0;
    const jointSymbol joints = symbol(b, end);
    if(joints.length == 0)
        return 0;
    const QTransform t = beamAxes(line).transform().scale(1, end == Beam::Nr ? -1 : 1); // the right end is a mirrored left end
    d->addFill(t.map(joints.gap), color(Colin::C_Background));
    d->addLine(t.map(joints.line), lineWidth, c);
    return joints.length;
}

static void addBeam(shapeLayers *d, const shownStructure &s, int i)
{
    const Beam &b = s.tw.beam(i);
    const QLineF line = s.toPixels.map(b.toQLineF());
    const double length = line.length();
    const QColor c = color(s.isDeformed() ? Colin::C_BeamRef : Colin::C_Beam);
    if(b.isSelected())
        (*d)[BeamHalos].addLine(straight(line.p1(), line.p2()), haloWidth, halo());

    shapeList *joints = &(*d)[s.isDeformed() ? ReferenceJoints : Joints];
    const double left = addJoints(joints, s, b, Beam::Nl, line, c),
                 right = addJoints(joints, s, b, Beam::Nr, {line.p2(), line.p1()}, c);
    if(left + right < length)
        (*d)[s.isDeformed() ? ReferenceBeams : Beams].addLine(straight(line.pointAt(left / length), line.pointAt(1 - right / length)),
                                                              s.isDeformed() ? lineWidth : beamWidth, c, Qt::SolidLine, Qt::FlatCap);
    if(length < 80)
        return;
    // three dashes on the side where a positive moment pulls
    const beamAxes middle({line.center(), line.p2()});
    QPainterPath dashes;
    for(const int x : {-10, 0, 10})
        dashes.addPath(straight({x - 3., 5.5}, {x + 3., 5.5}));
    (*d)[ReferenceBeams].addLine(middle.transform().map(dashes), thinWidth, c, Qt::SolidLine, Qt::FlatCap);
    if(s.elements.testFlag(Colin::numbers))
        (*d)[Labels].addLabel(middle.at({0, 9}), middle.across, QString::number(i), c, color(Colin::C_Background), 3);
}

static void addDeformedBeam(shapeLayers *d, const shownStructure &s, int i, const Result *result)
{
    const Beam &b = s.tw.beam(i);
    const BeamResult &r = *result->beams.at(i);
    const bool isPale = s.isPale(result);
    const QColor c = color(isPale ? Colin::C_BeamRef : Colin::C_Beam);
    const beamAxes axes(s.toPixels.map(b.toQLineF()));
    const auto moved = [&](double x)
    { return axes.at(QPointF(x + r.u(x) * s.tw.scaleU(), r.w(x) * s.tw.scaleU()) * s.zoom()); };

    const double l = b.l(), dx = l / 30; // the joints have the direction of this part
    const QLineF start(moved(0), moved(dx)), end(moved(l), moved(l - dx));
    shapeList *joints = &(*d)[isPale ? ReferenceJoints : Joints];
    const double from = addJoints(joints, s, b, Beam::Nl, start, c) * dx / start.length(),
                 to = l - addJoints(joints, s, b, Beam::Nr, end, c) * dx / end.length();
    if(from >= to)
        return;
    const int pieces = curvePieces(l * s.zoom());
    const auto point = [&](double piece)
    { return moved(from + (to - from) * piece / pieces); };
    QPainterPath path(point(0));
    for(int k = 1; k <= pieces; k++)
        addParabola(&path, point(k - 0.5), point(k));
    (*d)[isPale ? ReferenceBeams : Beams].addLine(path, beamWidth, c, Qt::SolidLine, Qt::FlatCap);
}

void addBeams(shapeLayers *d, const shownStructure &s)
{
    for(int i = 0; i < s.tw.beam_n(); i++)
    {
        addBeam(d, s, i);
        if(s.isDeformed())
            for(const Result *r : s.results())
                addDeformedBeam(d, s, i, r);
    }
}
