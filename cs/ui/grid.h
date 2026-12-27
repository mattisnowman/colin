// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GRID_H
#define GRID_H

#include <QPainter>
#include <QTransform>

#include "colors.h"

/* The grid behind the drawing. Its cells are a power of ten of a meter long,
 * the zoom is in pixels per meter */
namespace grid
{
    double cell(double zoom); // the drawing snaps to its lines
    void draw(QPainter *p, const QTransform &t, const QRect &rect, const colors &c);
    void drawOrigin(QPainter *p, const QTransform &t);
    void drawScale(QPainter *p, double zoom, const colors &c); // a bracket as long as one cell
} // namespace grid

#endif // GRID_H
