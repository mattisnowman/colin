// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "unitsettings.h"

#include <QSettings>

const QList<unitSettings::choices> &unitSettings::all()
{
    static const QStringList lengths = {"m", "cm", "mm"};
    static const QList<choices> all = {
        {tr("material constants"), "EUnit", 0, {"N/m\u00b2", "kN/m\u00b2", "kN/cm\u00b2", "N/cm\u00b2"}},
        {tr("cross sections"), "ProfUnit", 0, lengths},
        {tr("forces and moments"), "PMUnit", 2, {"N, N/m & Nm", "N, N/m & Ncm", "kN, kN/m & kNm", "kN, kN/m & kNcm"}},
        {tr("displacements"), "DisplacementUnit", 2, lengths},
        {tr("rotations"), "RotationUnit", 0, {"\u00b0", "rad", "mrad"}}};
    return all;
}

// in the order of the choices
static const Unit stresses[] = {{"N/m\u00b2", 1}, {"kN/m\u00b2", 1e-3}, {"kN/cm\u00b2", 1e-7}, {"N/cm\u00b2", 1e-4}};
static const Unit springs[] = {{"N/m", 1}, {"kN/m", 1e-3}, {"kN/cm", 1e-5}, {"N/cm", 1e-2}};
static const Unit momentSprings[] = {{"Nm/rad", 1}, {"kNm/rad", 1e-3}, {"kNm/rad", 1e-3}, {"Nm/rad", 1}};
static const Unit forces[] = {{"N", 1}, {"N", 1}, {"kN", 1e-3}, {"kN", 1e-3}};
static const Unit moments[] = {{"Nm", 1}, {"Ncm", 100}, {"kNm", 1e-3}, {"kNcm", 0.1}};
static const Unit lengths[] = {{"m", 1}, {"cm", 100}, {"mm", 1000}};
static const Unit rotations[] = {{"\u00b0", ANGLEPREFIX}, {"rad", 1}, {"mrad", 1000}};

Unit unitSettings::stress() const
{
    return stresses[chosen(Materials)];
}
Unit unitSettings::spring(const int &direction) const
{
    return (direction % 3 == 2 ? momentSprings : springs)[chosen(Materials)];
}
Unit unitSettings::height() const
{
    return lengths[chosen(CrossSections)];
}
Unit unitSettings::area() const
{
    return {height().name + QChar(0x00B2), pow(height().factor, 2)};
}
Unit unitSettings::inertia() const
{
    return {height().name + QChar(0x2074), pow(height().factor, 4)};
}
Unit unitSettings::force() const
{
    return forces[chosen(Forces)];
}
Unit unitSettings::moment() const
{
    return moments[chosen(Forces)];
}
Unit unitSettings::displacement() const
{
    return lengths[chosen(Displacements)];
}
Unit unitSettings::rotation() const
{
    return rotations[chosen(Rotations)];
}

QString Unit::number(const double &value, const char &format) const
{
    return unitSettings::instance().text(value * factor, format);
}

// the digits before the decimal point without the first one
static int exponent(const double &value)
{
    return std::log10(qMax(1., std::abs(value)));
}

QString unitSettings::text(const double &value, const char &format) const
{
    // nobody needs the decimals of a large force
    const int decimals = format == 'f' ? qMax(prec - exponent(value), 0) : prec + 1;
    const QString text = QString::number(value, format, decimals);
    return qFuzzyIsNull(value) || text.toDouble() == 0 ? "0" : text;
}

QString Unit::shortText(double value) const
{
    return unitSettings::instance().shortText(value * factor);
}

double Unit::toValue(const QString &text) const
{
    bool ok;
    const double number = unitSettings::toNumber(text, &ok);
    return ok ? number / factor : qQNaN();
}

double unitSettings::toNumber(const QString &text, bool *ok)
{
    const double number = QString(text).replace(',', '.').toDouble(ok);
    *ok = std::isfinite(number) && *ok; // Qt also reads "nan" and "inf"
    return number;
}

QString unitSettings::shortText(const double &value) const
{
    return QString::number(qFuzzyIsNull(value) ? 0 : value, 'g', qMin(prec + 1 + exponent(value), 8));
}

// the saved numbers start with 1
void unitSettings::loadSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    chosen_.clear();
    for(const choices &c : all())
        chosen_ << settings.value("EH/" + c.key, c.standard + 1).toInt() - 1;
    prec = settings.value("EH/precision", 3).toInt();
    emit settingschanged();
}

void unitSettings::saveSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    for(int i = 0; i < all().size(); i++)
        settings.setValue("EH/" + all().at(i).key, chosen(i) + 1);
    settings.setValue("EH/precision", prec);
}

void unitSettings::choose(const int &s, const int &unit)
{
    chosen_[s] = unit;
    emit settingschanged();
}

void unitSettings::setPrecision(const int &p)
{
    prec = p;
    emit settingschanged();
}
