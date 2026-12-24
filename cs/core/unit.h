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

#ifndef UNIT_H
#define UNIT_H

#include <QList>
#include <QString>

/* The unit of all lengths on the screen, everything is stored in meters */
struct unit
{
    QString name;
    double factor; // from meters

    static const QList<unit> &all();

    // power: 1 for lengths, 2 for areas, 4 for moments of inertia
    double value(double meters, int power = 1) const;
    QString text(double meters, int power = 1) const; // rounded, to read
    QString powerName(int power) const;               // e.g. cm⁴
};

QString numberText(double value);        // rounded, to read
QString editText(double value);          // to edit, without rounding errors
double fromText(QString text, bool *ok); // also with a decimal comma

#endif // UNIT_H
