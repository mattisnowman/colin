/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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
