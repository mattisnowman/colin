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

#ifndef REPORT_H
#define REPORT_H

#include <QSize>

#include "section.h"
#include "unit.h"

/* The calculation as it is written on paper, in HTML: the formulas of the parts with their
 * numbers, and the tables with the parallel axis theorem.
 * With only the formulas of the part shown there is the link "choose" for another one, the names
 * of the parts are links to their index. The sketches are pictures that have to be added */
QString report(const section &s, const unit &u, const QString &selectionColor, const QList<int> &selection = {}, int shown = -1);

// the picture of a part, or of triangle k of a polygon
QString sketchName(int i, int k);
const QSize sketchSize(260, 150);

// only A, I and the centre, or why there are none
QString mainResults(const section &s, const unit &u);

#endif // REPORT_H
