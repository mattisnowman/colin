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

#ifndef COVERAGE_H
#define COVERAGE_H

#include <QPolygonF>

#include "section.h"

/* The numbers of the parts are the ones in section::images().
 *
 * A piece of the cross section that is not plausible. The number of areas minus the number
 * of holes has to be 0 or 1 everywhere */
struct mistake
{
    int count;         // more than 1: areas overlap, less than 0: there is nothing to subtract from
    QList<int> parts;  // the areas or the holes there
    QPolygonF outline; // arcs are only approximated, to draw it
};

QList<mistake> findMistakes(const section &s);

// the parts of each piece that is not connected with the others, a corner is not enough. The largest one is the first
QList<QList<int>> findPieces(const section &s);

QStringList describeMistakes(const section &s);

#endif // COVERAGE_H
