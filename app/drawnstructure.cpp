// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawnstructure.h"

#include <QtMath>

static shapeLayers layersFor(const shownStructure &s)
{
    return shapeLayers(layerCount, shapeList(s.size));
}

static QList<shape> joined(shapeLayers *layers)
{
    for(const layer l : {Values, Labels})
        (*layers)[l].removeCovered();
    // nothing covers something else there
    for(const layer l : {LoadHalos, Diagrams, ValueDots, BeamHalos, ReferenceBeams, ReferenceJoints, Beams, Joints,
                         ReferenceSupports, Supports, NodeHalos, ReferenceNodes, Nodes})
        (*layers)[l].merge();
    QList<shape> all;
    for(shapeList &l : *layers)
        all.append(l.take());
    return all;
}

QList<shape> drawStructure(const shownStructure &s, const calculationMarks &marks)
{
    shapeLayers layers = layersFor(s);
    s.tw.calculateShapes();
    for(int i = 0; i < s.tw.load_n() && s.elements.testFlag(Colin::nload); i++)
        addLoad(&layers, s, s.tw.load(i));
    addDiagrams(&layers, s);
    addBeams(&layers, s);
    addNodes(&layers, s);
    addMarks(&layers, s, marks);
    return joined(&layers);
}

QList<shape> drawLoad(const shownStructure &s, const Load &l)
{
    shapeLayers layers = layersFor(s);
    addLoad(&layers, s, l);
    return joined(&layers);
}

beamAxes::beamAxes(const QLineF &line) :
    origin(line.p1())
{
    const double angle = qDegreesToRadians(line.angle());
    along = QPointF(cos(angle), -sin(angle));
    across = QPointF(sin(angle), cos(angle));
}

QPainterPath arc(const QPointF &middle, double radius, double start, double span)
{
    const QRectF square(middle.x() - radius, middle.y() - radius, 2 * radius, 2 * radius);
    QPainterPath path;
    path.arcMoveTo(square, start);
    path.arcTo(square, start, span);
    return path;
}

void addArcArrow(shapeList *d, const QPointF &middle, double radius, double start, double span, double width, const QColor &c)
{
    const double length = arrowHead + 2 * (width - lineWidth), end = qDegreesToRadians(start + span);
    const QPointF direction = QPointF(-sin(end), -cos(end)) * (span > 0 ? 1 : -1);
    d->addLine(arc(middle, radius, start, span), width, c);
    d->addHead(middle + QPointF(cos(end), -sin(end)) * radius + direction * length, direction, length, c);
}
