// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
    static unit current; // chosen in the settings

    // power: 1 for lengths, 2 for areas, 4 for moments of inertia
    double value(double meters, int power = 1) const;
    QString text(double meters, int power = 1) const; // rounded, to read
    QString powerName(int power) const;               // e.g. cm⁴
};

QString numberText(double value);        // rounded, to read
QString editText(double value);          // to edit, without rounding errors
double fromText(QString text, bool *ok); // also with a decimal comma

#endif // UNIT_H
