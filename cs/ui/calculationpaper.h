// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATIONPAPER_H
#define CALCULATIONPAPER_H

#include <QTextDocument>

#include "colors.h"
#include "report.h"

/* The look of the calculation on the screen and in print: the font, and a sketch of each part
 * with the names in its formulas */
namespace calculationPaper
{
    QFont font(double size); // in points
    QString styleSheet(const colors &c, const QFont &font);
    void addSketches(QTextDocument *text, const section &s, const colors &c, int shown = -1); // of one part or all
} // namespace calculationPaper

#endif // CALCULATIONPAPER_H
