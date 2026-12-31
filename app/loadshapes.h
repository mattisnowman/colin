// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LOADSHAPES_H
#define LOADSHAPES_H

#include <QPainterPath>

#include "load.h"

void addParabola(QPainterPath *path, const QPointF &middle, const QPointF &end); // through these points

const double momentRadius = 50; // pixels, of the arcs
const double fullArc = 345;     // degrees, a longer one would not fit on the circle

double arcAngle(double length); // degrees, the arc of a moment is as long as the arrow of a force would be
// pixels of the arc for 1 rad, it is never smaller than the rotation
inline double rotationScale(double scaleU)
{
    return momentRadius * qMax(1., scaleU);
}

/* The wide arrows of a force, moment or double load in pixels, seen from the node that it acts on.
 * angle: of the beam in degrees, scale: pixels for 1 N, 1 Nm or 1 rad */
QPainterPath blockArrows(const Load &l, double angle, double scale);

/* Wide arrows side by side like in the icon, each one covers the edge of the next one */
struct lineLoadShape
{
    lineLoadShape(QPolygonF outline); // see Load::outline(), as big as the shape should be
    QPainterPath area, lines;         // the area crosses itself where a load ends at 0
};

#endif // LOADSHAPES_H
