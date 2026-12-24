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

#include "section.h"
#include "unit.h"

/* The calculation as it is written on paper, in HTML: the formulas of all parts with their
 * numbers, and the tables with the parallel axis theorem.
 * The names of the parts are links to their index, each one has the anchor part<index> */
QString report(const section &s, const unit &u, const QString &selectionColor, const QList<int> &selection = {});

// only A, I and the centre, or why there are none
QString mainResults(const section &s, const unit &u);

#endif // REPORT_H
