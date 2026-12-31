// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWING_H
#define DRAWING_H

#include <QPainter>

/* What the drawings and calculations of both programs have in common. All distances are in pixels */
QColor faded(QColor color, int alpha);
QColor paleColor(const QColor &color, const QColor &base); // for selected rows, without transparency: their parts overlap

namespace drawing
{
    QColor axisColor(int direction); // the first axis, the second one, rotation
    double cell(double zoom);        // of the grid, a power of ten in meters. The zoom is in pixels per meter
    // thin ones, in the color of the pen
    void drawArrow(QPainter *p, const QPointF &from, const QPointF &to, double head = 11);
    void drawHead(QPainter *p, const QPointF &tip, const QPointF &direction, double length); // the direction has the length 1
    QPolygonF head(const QPointF &tip, const QPointF &direction, double length);
} // namespace drawing

#endif // DRAWING_H
