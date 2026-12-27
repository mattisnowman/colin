// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLORS_H
#define COLORS_H

#include <QColor>

/* The colors of the drawing, the same as in Colin */
struct colors
{
    QColor background, grid, ink, mistake, reference, selection;

    QColor area(int i) const;     // like the load sets
    static const colors &light(); // also for printing
    static const colors &dark();
    static const colors &current();
};

#endif // COLORS_H
