// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DRAWNSECTION_H
#define DRAWNSECTION_H

#include "colors.h"
#include "section.h"
#include "shapes.h"

/* What is drawn of a cross section */
struct sectionDrawing
{
    struct line // in pixels
    {
        QPainterPath path;
        QColor color;
    };
    struct handle
    {
        QPointF place;
        QColor color;
    };

    section shown;
    QTransform toPixels;
    QSizeF size;
    colors c;
    QList<int> selection;
    int hovered = -1;
    bool triangles = false; // of the polygons
    QList<line> dashed = {};
    QList<handle> corners = {};
};

/* The areas in different colors, the holes cut out, the axes through the centre and hatched what is not plausible */
QList<shape> drawSection(const sectionDrawing &d);

// where the handles of a part are in pixels, a tiny part has none
QList<QPointF> handlePositions(const part &q, const QTransform &t);

#endif // DRAWNSECTION_H
