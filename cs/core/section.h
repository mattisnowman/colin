// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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

    // First all parts, then the mirror images of all of them, also if they are on the axis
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
