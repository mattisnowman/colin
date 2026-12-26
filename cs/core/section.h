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

/* A part as it is drawn, or one of its mirror images */
struct image
{
    part shape;
    int original; // the index of the drawn part
    int primes;   // 0 for the drawn part itself

    QString number() const { return QString::number(original + 1) + QString(primes, QChar(0x2032)); } // like 1′
};

/* The whole cross section. The areas of all parts are added, those of the holes subtracted */
class section
{
public:
    QList<part> parts; // without the mirror images
    // about the axes of the coordinate system
    bool symmetricX = false, symmetricY = false;

    // First all parts, then their mirror images. A part that is symmetric itself has none
    QList<image> images() const;
    section whole() const; // the images as parts

    areaValues values() const; // only A is right if it is not more than 0
    QRectF bounds() const;     // of the parts without the holes
    QRectF extent() const;     // of all parts and images
    double tolerance() const;  // for lengths, the user might enter rounded numbers

    bool operator==(const section &other) const = default;
};

principalValues principal(const areaValues &v);
bool isPossible(const areaValues &v); // false if there are holes where nothing is
bool isRotated(const areaValues &v);  // the principal axes are not x and y

#endif // SECTION_H
