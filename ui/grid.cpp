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

#include "grid.h"

#include "gridlines.h"

grid *grid::instance_ = 0;

void grid::loadSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    maxabs = settings.value("grid/maxabs", 200).toInt();
    minabs = maxabs / 10 - 1;
}

void grid::saveSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    settings.setValue("grid/maxabs", maxabs);
}

// The size of a cell in pixels, it is 10^exponent meters long. The zoom has to be finite and more than 0
double grid::cellSize(double zoom, int *exponent) const
{
    int e = 0;
    for(; zoom > maxabs; e--)
        zoom /= 10;
    for(; zoom < minabs; e++)
        zoom *= 10;
    if(exponent)
        *exponent = e;
    return zoom;
}

void grid::drawGrid(QPainter *p, const QTransform &t, const QRect &rect)
{
    const double z = cellSize(t.m11());
    gridLines::draw(p, QPointF(t.dx(), t.dy()), rect, z, z < (maxabs + minabs) / 2 ? z / 2 : z / 4, backgroundColor(), gridColor());
}

void grid::drawCordsys(QPainter *p)
{
    QPoint po[3];
    po[0] = QPoint(40, -3);
    po[1] = QPoint(40, 3);
    po[2] = QPoint(48, 0);
    p->setPen(gridLines::axisColor(0));
    p->setBrush(gridLines::axisColor(0));
    p->drawLine(-10, 0, 40, 0);
    p->drawPolygon(po, 3);

    po[0] = QPoint(-3, 40);
    po[1] = QPoint(3, 40);
    po[2] = QPoint(0, 48);
    p->setPen(gridLines::axisColor(1));
    p->setBrush(gridLines::axisColor(1));
    p->drawLine(0, -10, 0, 40);
    p->drawPolygon(po, 3);

    po[0] = QPoint(27, 0);
    po[1] = QPoint(33, 0);
    po[2] = QPoint(30, -8);

    QTransform t;
    t.rotate(-45);

    for(int i = 0; i < 3; i++)
        po[i] = t.map(po[i]);
    p->setPen(gridLines::axisColor(2));
    p->setBrush(gridLines::axisColor(2));
    p->drawArc(-30, -30, 60, 60, -45 * 16, 90 * 16);
    p->drawPolygon(po, 3);
}

void grid::drawScale(QPainter *p, double zoom)
{
    int exponent;
    const double cell = cellSize(zoom, &exponent);
    gridLines::drawScale(p, cell, exponent, viewPortSettings::instance().ink());
}

// moves the length in pixels to the nearest line of the grid if it is in the range
bool grid::gridCatch(double *length, double zoom, const int &range)
{
    if(!(zoom > 0) || !qIsFinite(zoom)) // there is no grid with 0, inf and nan
        return false;
    const double distance = std::remainder(*length, cellSize(zoom));
    if(fabs(distance) >= range)
        return false;
    *length -= distance;
    return true;
}

bool grid::gridCatch(QPointF *point, const QTransform &t, const int &range)
{
    const QPointF origin(t.dx(), t.dy());
    QPointF p = *point - origin;
    if(!gridCatch(&p.rx(), t.m11(), range) || !gridCatch(&p.ry(), t.m11(), range))
        return false;
    *point = p + origin;
    return true;
}
