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
