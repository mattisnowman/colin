// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
