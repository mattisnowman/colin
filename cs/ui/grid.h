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

#ifndef GRID_H
#define GRID_H

#include <QPainter>
#include <QTransform>

#include "colors.h"

/* The grid behind the drawing. Its cells are a power of ten of a meter long,
 * the zoom is in pixels per meter */
namespace grid
{
    double step(double zoom); // between the thin lines, the drawing snaps to them
    void draw(QPainter *p, const QTransform &t, const QRect &rect, const colors &c);
    void drawOrigin(QPainter *p, const QTransform &t);
    void drawScale(QPainter *p, double zoom, const colors &c); // a bracket as long as one cell
} // namespace grid

#endif // GRID_H
