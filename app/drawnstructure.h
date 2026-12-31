// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWNSTRUCTURE_H
#define DRAWNSTRUCTURE_H

#include "calculationmarks.h"
#include "drawing.h"
#include "shapes.h"
#include "structure.h"
#include "viewportsettings.h"

// all sizes in pixels
const double beamWidth = 3;
const double thinWidth = 1;
const double nodeRadius = 4;

/* What is drawn, from the bottom to the top */
enum layer
{
    LoadHalos,
    Loads,
    HotSpots,
    Diagrams,
    ValueDots,
    Values,
    BeamHalos,
    ReferenceBeams,
    ReferenceJoints,
    Beams,
    Joints,
    ReferenceSupports,
    Supports,
    NodeHalos,
    ReferenceNodes,
    Nodes,
    Reactions,
    Marks,
    Labels,
    layerCount
};
using shapeLayers = QList<shapeList>;

/* What a viewport shows */
struct shownStructure
{
    const Structure &tw;
    const QTransform toPixels; // from meters
    const QSizeF size;         // of the viewport
    const Colin::Elements elements = {};
    const Result *const highlighted = nullptr; // the combination with its line at the mouse, the others are pale

    double zoom() const { return toPixels.m11(); }
    // of all active combinations, they are drawn over each other
    QList<const Result *> results() const { return tw.activeResults(); }
    bool isPale(const Result *r) const { return highlighted && r != highlighted; }
    // then the deformed structure is the important one
    bool isDeformed() const { return elements.testFlag(Colin::u) && !results().isEmpty(); }
};

QList<shape> drawStructure(const shownStructure &s, const calculationMarks &marks = {});
QList<shape> drawLoad(const shownStructure &s, const Load &l); // nothing else

// each kind of object has its own file
void addLoad(shapeLayers *d, const shownStructure &s, const Load &l);
void addDiagrams(shapeLayers *d, const shownStructure &s);
void addBeams(shapeLayers *d, const shownStructure &s); // also in their deformed shape
void addNodes(shapeLayers *d, const shownStructure &s); // with their supports and reactions
void addMarks(shapeLayers *d, const shownStructure &s, const calculationMarks &marks);

/* A place on the line of a diagram */
struct diagramPlace
{
    const Result *result = nullptr; // no line is near
    int beam = -1;
    double x = 0;
};
diagramPlace nearestDiagram(const shownStructure &s, const QPointF &mouse, double range); // pixels

/* The coordinates of a beam, x goes from its left to its right node */
struct beamAxes
{
    explicit beamAxes(const QLineF &line);
    QPointF at(const QPointF &p) const { return origin + direction(p); }
    QPointF direction(const QPointF &d) const { return along * d.x() + across * d.y(); }
    QTransform transform() const { return QTransform(along.x(), along.y(), across.x(), across.y(), origin.x(), origin.y()); }

    QPointF origin, along, across;
};

inline QColor color(Colin::Color c)
{
    return viewPortSettings::instance().color(c);
}
inline QColor halo()
{
    return faded(color(Colin::C_Selection), 90);
}
const double haloWidth = 10;

// A part of a circle with a head at its end, the angles are in degrees and counter-clockwise
void addArcArrow(shapeList *d, const QPointF &middle, double radius, double start, double span, double width, const QColor &c);
QPainterPath arc(const QPointF &middle, double radius, double start, double span);
inline int curvePieces(double length) // parabolas along a beam, in pixels
{
    return qBound(2, int(length / 20), 12);
}

#endif // DRAWNSTRUCTURE_H
