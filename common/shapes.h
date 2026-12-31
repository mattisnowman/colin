// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SHAPES_H
#define SHAPES_H

#include <optional>

#include <QCanvasLinearGradient>
#include <QFont>
#include <QPainterPath>

/* A part of a drawing in pixels: a line, the inside of a path, or a box with a text */
struct shape
{
    struct textPiece
    {
        QString text;
        QFont font;
        QPointF place; // on its baseline
        bool operator==(const textPiece &) const = default;
    };

    QPainterPath path = {};
    QColor color = {};
    double width = 0; // of a line
    Qt::PenCapStyle ends = Qt::RoundCap;
    std::optional<QCanvasLinearGradient> gradient = {}; // instead of the color
    QList<textPiece> text = {};
    QColor ink = {};
    bool isFramed = false;
    bool operator==(const shape &) const = default;
};

const double lineWidth = 1.5; // symbols, loads, diagrams and parts
const double arrowHead = 11;

/* Shapes from the bottom to the top, only what is seen */
class shapeList
{
public:
    explicit shapeList(const QSizeF &size); // of the drawing

    void addFill(const QPainterPath &path, const QColor &color) { add({path, color}); }
    void addGradient(const QPolygonF &area, const QCanvasLinearGradient &gradient);
    void addLine(const QPainterPath &path, double width, const QColor &color, Qt::PenStyle style = Qt::SolidLine, Qt::PenCapStyle ends = Qt::RoundCap);
    void addDot(const QPointF &middle, double radius, const QColor &color);
    void addHead(const QPointF &tip, const QPointF &direction, double length, const QColor &color); // the direction has the length 1
    void addArrow(const QPointF &from, const QPointF &to, double width, const QColor &color, double head = arrowHead, Qt::PenStyle style = Qt::SolidLine);
    // side tells where the text is as seen from the place: -1, 0 or 1 in both directions.
    // The number of an object has a frame
    void addLabel(const QPointF &place, const QPointF &side, const QString &html, const QColor &ink, const QColor &background, double frameRadius = 0);

    // What looks the same becomes one path, if the order does not matter. Every path is a call of the graphics card
    void merge();
    void removeCovered(); // labels below other ones, nobody can read them

    QList<shape> take() { return std::move(all); }

private:
    void add(const shape &s);

    QRectF seen;
    QList<shape> all;
};

QPainterPath straight(const QPointF &from, const QPointF &to);

#endif // SHAPES_H
