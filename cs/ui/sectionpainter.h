// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SECTIONPAINTER_H
#define SECTIONPAINTER_H

#include <QPainter>
#include <QTransform>

#include "colors.h"
#include "section.h"
#include "unit.h"

/* Draws the cross section, on the screen and for printing: the areas in different colors, the
 * holes cut out, the axes through the centre and hatched what is not plausible */
void drawSection(QPainter *p, const QTransform &t, const section &s, const colors &c, const QList<int> &selection, bool triangles);

// in the upper right corner
void drawResults(QPainter *p, const QSize &size, const section &s, const unit &u, const colors &c);

// so that rect is in the middle of the size, beside the results. The y axis goes up
QTransform fit(const QRectF &rect, const QSize &widget);

void drawArrow(QPainter *p, const QPointF &from, const QPointF &to);

// a white circle that can be dragged, in the color of the pen
void drawHandle(QPainter *p, const QPointF &po, const colors &c);

// where the handles of a part are in pixels, a tiny part has none
QList<QPointF> handlePositions(const part &q, const QTransform &t);

#endif // SECTIONPAINTER_H
