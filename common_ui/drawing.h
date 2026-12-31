// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWING_H
#define DRAWING_H

#include <QPainter>

/* What the drawings and calculations of both programs have in common. All distances are in pixels */
QColor faded(QColor color, int alpha);
QColor paleColor(const QColor &color, const QColor &base); // for selected rows, without transparency: their parts overlap
QPen haloPen(const QColor &selection, double width = 10);  // the glow around a selected object, which keeps its own color

namespace drawing
{
    QColor axisColor(int direction); // the first axis, the second one, rotation
    // The grid behind the drawing. t is from meters to pixels, the zoom has to be finite and more than 0
    double cell(double zoom); // a power of ten in meters, the drawing snaps to its lines
    void drawGrid(QPainter *p, const QTransform &t, const QRect &rect, const QColor &background, const QColor &color);
    void drawAxes(QPainter *p, const QTransform &t, bool upwards); // from the origin to the right, and up or down
    void drawScale(QPainter *p, double zoom, const QColor &ink);   // a bracket as long as a cell, its length is to the right
    // while objects are selected or an area to zoom is dragged
    void drawFrame(QPainter *p, const QPointF &from, const QPointF &to, const Qt::PenStyle &outline = Qt::SolidLine);
    // lines through the mouse to draw a point, with its coordinates
    void drawCursor(QPainter *p, const QRect &rect, const QPointF &mouse, const QString &x, const QString &y, const QColor &ink, const QPalette &palette);
    // behind a label, a frame has the color of the pen
    void drawLabelBox(QPainter *p, const QRectF &box, const QColor &background, double frameRadius);
    // thin ones, in the color of the pen
    void drawArrow(QPainter *p, const QPointF &from, const QPointF &to, double head = 11);
    void drawHead(QPainter *p, const QPointF &tip, const QPointF &direction, double length);   // the direction has the length 1
    void drawPaper(QPainter *p, const QPoint &origin, const QRect &rect, const QColor &color); // squared
} // namespace drawing

#endif // DRAWING_H
