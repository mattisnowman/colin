// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "grid.h"

#include <cmath>

#include "gridlines.h"

static int exponent(double zoom)
{
    const double smallest = 20; // pixels
    return int(std::ceil(std::log10(smallest / zoom)));
}

double grid::cell(double zoom)
{
    return std::pow(10., exponent(zoom));
}

void grid::draw(QPainter *p, const QTransform &t, const QRect &rect, const colors &c)
{
    p->fillRect(rect, c.background);
    gridLines::draw(p, QPointF(t.dx(), t.dy()), rect, cell(t.m11()) * t.m11(), c.grid);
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
