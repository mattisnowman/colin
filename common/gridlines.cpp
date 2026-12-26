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

#include "gridlines.h"

#include <cmath>

QColor gridLines::axisColor(int direction)
{
    static const QColor colors[] = {QColor(47, 158, 91), QColor(43, 111, 232), QColor(224, 72, 62)};
    return colors[direction];
}

static void drawLines(QPainter *p, const QPointF &origin, const QRectF &rect, double distance)
{
    for(double x = std::fmod(origin.x(), distance); x < rect.right(); x += distance)
        p->drawLine(QLineF(x, rect.top(), x, rect.bottom()));
    for(double y = std::fmod(origin.y(), distance); y < rect.bottom(); y += distance)
        p->drawLine(QLineF(rect.left(), y, rect.right(), y));
}

void gridLines::draw(QPainter *p, const QPointF &origin, const QRect &rect, double cell, double fine, const QColor &background, const QColor &color)
{
    const auto mixed = [](int line, int behind)
    { return line / 3 + behind * 2 / 3; };
    p->fillRect(rect, background);
    p->setPen(QPen(QColor(mixed(color.red(), background.red()), mixed(color.green(), background.green()), mixed(color.blue(), background.blue())), 0.1));
    drawLines(p, origin, rect, fine);
    p->setPen(QPen(color, 1));
    drawLines(p, origin, rect, cell);
}

// 10^exponent meters
static QString lengthText(int exponent)
{
    if(exponent >= 3 && exponent < 6)
        return QString("%1 km").arg(qRound(std::pow(10., exponent - 3)));
    if(exponent >= 0 && exponent < 3)
        return QString("%1 m").arg(qRound(std::pow(10., exponent)));
    if(exponent == -1 || exponent == -2)
        return QString("%1 cm").arg(qRound(std::pow(10., exponent + 2)));
    if(exponent == -3)
        return QString("1 mm");
    return QString("1e%1 m").arg(exponent);
}

void gridLines::drawScale(QPainter *p, double cell, int exponent, const QColor &ink)
{
    const int x = 10;
    const int w = qRound(cell);
    const QPoint bracket[] = {QPoint(x, 12), QPoint(x, 18), QPoint(x + w, 18), QPoint(x + w, 12)};
    p->setRenderHint(QPainter::Antialiasing, false);
    p->setPen(QPen(ink, 2, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    p->setBrush(Qt::NoBrush);
    p->drawPolyline(bracket, 4);
    p->drawText(QRect(x + w + 8, 5, 100, 20), Qt::AlignLeft | Qt::AlignVCenter | Qt::TextDontClip, lengthText(exponent));
}

void gridLines::drawPaper(QPainter *p, const QPoint &origin, const QRect &rect, QColor color)
{
    color.setAlpha(30);
    p->setPen(color);
    drawLines(p, origin, rect, 20);
}

void gridLines::drawFrame(QPainter *p, const QPointF &from, const QPointF &to, const Qt::PenStyle &outline)
{
    QLinearGradient gradient(from, to);
    gradient.setColorAt(0, QColor(255, 138, 0, 100));
    gradient.setColorAt(1, QColor(120, 52, 75, 100));
    p->setPen(QPen(QColor(255, 138, 0), 1, outline));
    p->setBrush(gradient);
    p->drawRect(QRectF(from, to));
}
