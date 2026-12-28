// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLORS_H
#define COLORS_H

#include "colorsettings.h"

/* The colors of the drawing. They start with the ones of Colin */
struct colors
{
    QColor background, grid, ink, mistake, reference, selection;

    QColor area(int i) const;     // like the load sets
    static colorSettings &settings();
    static colors light() { return of(false); } // for printing
    static colors current() { return of(appearance::isDark()); }

private:
    static colors of(bool dark);
};

#endif // COLORS_H
