// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "drawing.h"

#include <cmath>

QColor faded(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

QColor paleColor(const QColor &color, const QColor &base)
{
    const auto mix = [](int a, int b)
    { return (a + 3 * b) / 4; };
    return QColor(mix(color.red(), base.red()), mix(color.green(), base.green()), mix(color.blue(), base.blue()));
}

QColor drawing::axisColor(int direction)
{
    static const QColor colors[] = {QColor(47, 158, 91), QColor(43, 111, 232), QColor(224, 72, 62)};
    return colors[direction];
}

double drawing::cell(double zoom)
{
    const double smallest = 20; // pixels
    return std::pow(10., std::ceil(std::log10(smallest / zoom)));
}

void drawing::drawArrow(QPainter *p, const QPointF &from, const QPointF &to, double head)
{
    if(from == to)
        return;
    const QPointF d = (to - from) / QLineF(from, to).length();
    p->drawLine(from, to - d * head);
    drawHead(p, to, d, head);
}

void drawing::drawHead(QPainter *p, const QPointF &tip, const QPointF &direction, double length)
{
    QPen pen = p->pen();
    pen.setStyle(Qt::SolidLine); // also of a dashed line
    p->setPen(pen);
    p->setBrush(pen.color());
    p->drawPolygon(head(tip, direction, length));
}

QPolygonF drawing::head(const QPointF &tip, const QPointF &direction, double length)
{
    const QPointF base = tip - direction * length, side = QPointF(-direction.y(), direction.x()) * length * 0.35;
    return {tip, base + side, base - side, tip};
}
