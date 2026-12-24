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

#ifndef SECTION_H
#define SECTION_H

#include "part.h"

/* The larger and the smaller moment of inertia, and the direction of the axis of the larger one */
struct principalValues
{
    double I1, I2;
    double angle; // in degrees
};

/* The whole cross section. The areas of all parts are added, those of the holes subtracted */
class section
{
public:
    QList<part> parts;

    areaValues values() const; // only A is right if it is not more than 0
    QRectF bounds() const;     // of the parts without the holes
    QRectF extent() const;     // of all parts
    double tolerance() const;  // for lengths, the user might enter rounded numbers

    bool operator==(const section &other) const = default;
};

principalValues principal(const areaValues &v);
bool isPossible(const areaValues &v); // false if there are holes where nothing is
bool isRotated(const areaValues &v);  // the principal axes are not x and y

#endif // SECTION_H
