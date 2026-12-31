// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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

/* A piece of what is seen of the areas. The outline goes back below the way that it came above, so
 * the point i is above or below the point size - 1 - i */
struct visiblePiece
{
    int part;
    QPolygonF outline;
};

QList<visiblePiece> visiblePieces(const section &s);

// which one of the parts at a place is seen: the smallest area, a larger one can be below a hole. -1 if there is none
int seenPart(const QList<part> &all, const QList<int> &there);

// the parts of each piece that is not connected with the others, a corner is not enough. The largest one is the first
QList<QList<int>> findPieces(const section &s);

QStringList describeMistakes(const section &s);

#endif // COVERAGE_H
