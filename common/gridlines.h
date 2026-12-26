/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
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

#ifndef GRIDLINES_H
#define GRIDLINES_H

#include <QPainter>

/* What the drawings and calculations of both programs have in common. All distances are in pixels */
namespace gridLines
{
    QColor axisColor(int direction); // the first axis, the second one, rotation
    // the cells, and paler lines at the distance fine
    void draw(QPainter *p, const QPointF &origin, const QRect &rect, double cell, double fine, const QColor &background, const QColor &color);
    // a bracket as long as a cell of 10^exponent meters, its length is to the right
    // while objects are selected or an area to zoom is dragged
    void drawFrame(QPainter *p, const QPointF &from, const QPointF &to, const Qt::PenStyle &outline = Qt::SolidLine);
    void drawScale(QPainter *p, double cell, int exponent, const QColor &ink);
    void drawPaper(QPainter *p, const QPoint &origin, const QRect &rect, QColor color); // squared
} // namespace gridLines

#endif // GRIDLINES_H
