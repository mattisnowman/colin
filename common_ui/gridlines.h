// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef GRIDLINES_H
#define GRIDLINES_H

#include <QPainter>

/* What the drawings and calculations of both programs have in common. All distances are in pixels */
QColor faded(QColor color, int alpha);

namespace gridLines
{
    QColor axisColor(int direction); // the first axis, the second one, rotation
    void draw(QPainter *p, const QPointF &origin, const QRect &rect, double distance, const QColor &color);
    // a bracket as long as a cell of 10^exponent meters, its length is to the right
    // while objects are selected or an area to zoom is dragged
    void drawFrame(QPainter *p, const QPointF &from, const QPointF &to, const Qt::PenStyle &outline = Qt::SolidLine);
    void drawScale(QPainter *p, double cell, int exponent, const QColor &ink);
    void drawPaper(QPainter *p, const QPoint &origin, const QRect &rect, const QColor &color); // squared
} // namespace gridLines

#endif // GRIDLINES_H
