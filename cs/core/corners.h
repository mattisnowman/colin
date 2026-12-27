// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORNERS_H
#define CORNERS_H

#include "section.h"

/* A corner of the outline between two straight edges */
struct corner
{
    QPointF p;
    double from, angle; // the smaller side of it, counter-clockwise in degrees, angle is less than 180
    bool inner;         // nothing is on the smaller side, like where two boxes meet
    double maxRadius;   // if no other one is rounded
};

QList<corner> findCorners(const section &s);

// if all of them are rounded with the same one
double maxRadius(const QList<corner> &corners);

/* A square, or a polygon if the angle is not a right one, and a sector. An inner corner gets the
 * square without the sector, an outer one loses it */
QList<part> rounding(const corner &c, double radius);

#endif // CORNERS_H
