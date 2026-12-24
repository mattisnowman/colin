/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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
