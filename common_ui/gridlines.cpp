// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "gridlines.h"

#include <cmath>

QColor faded(QColor color, int alpha)
{
    color.setAlpha(alpha);
    return color;
}

QColor gridLines::axisColor(int direction)
{
    static const QColor colors[] = {QColor(47, 158, 91), QColor(43, 111, 232), QColor(224, 72, 62)};
    return colors[direction];
}

void gridLines::draw(QPainter *p, const QPointF &origin, const QRect &rect, double distance, const QColor &color)
{
    p->setPen(color);
    for(double x = std::fmod(origin.x(), distance); x < rect.right(); x += distance)
        p->drawLine(QLineF(x, rect.top(), x, rect.bottom()));
    for(double y = std::fmod(origin.y(), distance); y < rect.bottom(); y += distance)
        p->drawLine(QLineF(rect.left(), y, rect.right(), y));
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

void gridLines::drawPaper(QPainter *p, const QPoint &origin, const QRect &rect, const QColor &color)
{
    draw(p, origin, rect, 20, faded(color, 30));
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
