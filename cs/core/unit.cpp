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

#include "unit.h"

#include <cmath>

const QList<unit> &unit::all()
{
    static const QList<unit> units = {{"mm", 1000}, {"cm", 100}, {"m", 1}};
    return units;
}

double unit::value(double meters, int power) const
{
    return meters * std::pow(factor, power);
}

QString unit::text(double meters, int power) const
{
    return numberText(value(meters, power));
}

static QString superscript(const QString &number)
{
    static const QString digits = "⁰¹²³⁴⁵⁶⁷⁸⁹";
    QString s;
    for(const QChar c : number)
        s += c == '-' ? QChar(0x207b) : digits[c.digitValue()];
    return s;
}

QString unit::powerName(int power) const
{
    return power == 1 ? name : name + superscript(QString::number(power));
}

QString numberText(double value)
{
    QString text = QString::number(value, 'g', 5);
    const int e = text.indexOf('e');
    if(e >= 0)
        text = text.left(e) + "·10" + superscript(QString::number(text.mid(e + 1).toInt()));
    return text.replace("-", "−");
}

QString editText(double value)
{
    return QString::number(std::abs(value) < 1e-9 ? 0 : value, 'g', 9);
}

double fromText(QString text, bool *ok)
{
    return text.replace(',', '.').replace("−", "-").toDouble(ok);
}
