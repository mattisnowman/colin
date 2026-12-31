// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "unit.h"

#include <cmath>

const QList<unit> &unit::all()
{
    static const QList<unit> units = {{"mm", 1000}, {"cm", 100}, {"m", 1}};
    return units;
}

unit unit::current = all()[1];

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
    const double number = text.replace(',', '.').replace("−", "-").toDouble(ok);
    *ok = std::isfinite(number) && *ok; // Qt also reads "nan" and "inf"
    return number;
}
