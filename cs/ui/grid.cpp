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

#include "grid.h"

#include <cmath>

#include "gridlines.h"

static int exponent(double zoom)
{
    const double smallest = 20; // pixels
    return int(std::ceil(std::log10(smallest / zoom)));
}

static double cell(double zoom)
{
    return std::pow(10., exponent(zoom));
}

double grid::step(double zoom)
{
    const double pixels = cell(zoom) * zoom;
    return cell(zoom) / (pixels < 50 ? 2 : (pixels < 100 ? 5 : 10));
}

void grid::draw(QPainter *p, const QTransform &t, const QRect &rect, const colors &c)
{
    const double zoom = t.m11();
    gridLines::draw(p, QPointF(t.dx(), t.dy()), rect, cell(zoom) * zoom, step(zoom) * zoom, c.background, c.grid);
}

void grid::drawOrigin(QPainter *p, const QTransform &t)
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->translate(t.dx(), t.dy());
    const auto drawAxis = [&](const QColor &color)
    {
        p->setPen(color);
        p->setBrush(color);
        p->drawLine(-10, 0, 40, 0);
        p->drawPolygon(QPolygon({QPoint(40, -3), QPoint(40, 3), QPoint(48, 0)}));
    };
    drawAxis(gridLines::axisColor(0));
    p->rotate(-90); // y goes up
    drawAxis(gridLines::axisColor(1));
    p->restore();
}

void grid::drawScale(QPainter *p, double zoom, const colors &c)
{
    gridLines::drawScale(p, cell(zoom) * zoom, exponent(zoom), c.ink);
}
