/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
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

#include "unitsettings.h"

#include <QSettings>

unitSettings *unitSettings::instance_ = 0;

struct unit
{
    const char *name;
    double factor; // from the SI unit
};

// in the order of EUnits
static const unit stresses[] = {{"N/m\u00b2", 1}, {"kN/m\u00b2", 1e-3}, {"kN/cm\u00b2", 1e-7}, {"N/cm\u00b2", 1e-4}};
static const unit springs[] = {{"N/m", 1}, {"kN/m", 1e-3}, {"kN/cm", 1e-5}, {"N/cm", 1e-2}};
static const unit momentSprings[] = {{"Nm/rad", 1}, {"kNm/rad", 1e-3}, {"kNm/rad", 1e-3}, {"Nm/rad", 1}};
// in the order of PMUnits
static const unit forces[] = {{"N", 1}, {"N", 1}, {"kN", 1e-3}, {"kN", 1e-3}};
static const unit moments[] = {{"Nm", 1}, {"Ncm", 100}, {"kNm", 1e-3}, {"kNcm", 0.1}};
// in the order of crossSectionUnits
static const unit lengths[] = {{"m", 1}, {"cm", 100}, {"mm", 1000}};

// the enums start with 1
QString unitSettings::unitE() const
{
    return stresses[EUnit - 1].name;
}
QString unitSettings::unitF() const
{
    return springs[EUnit - 1].name;
}
QString unitSettings::unitFM() const
{
    return momentSprings[EUnit - 1].name;
}
QString unitSettings::unitP() const
{
    return forces[PMUnit - 1].name;
}
QString unitSettings::unitM() const
{
    return moments[PMUnit - 1].name;
}
QString unitSettings::unitLength() const
{
    return lengths[crossSectionUnit - 1].name;
}

double unitSettings::Eprefix() const
{
    return stresses[EUnit - 1].factor;
}
double unitSettings::Fprefix() const
{
    return springs[EUnit - 1].factor;
}
double unitSettings::FMprefix() const
{
    return momentSprings[EUnit - 1].factor;
}
double unitSettings::Pprefix() const
{
    return forces[PMUnit - 1].factor;
}
double unitSettings::Mprefix() const
{
    return moments[PMUnit - 1].factor;
}
double unitSettings::Profprefix() const
{
    return lengths[crossSectionUnit - 1].factor;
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

double unitSettings::toNumber(const QString &text, bool *ok)
{
    const double number = text.toDouble(ok);
    *ok = std::isfinite(number) && *ok; // Qt also reads "nan" and "inf"
    return number;
}

QString unitSettings::shortText(const double &value) const
{
    return QString::number(qFuzzyIsNull(value) ? 0 : value, 'g', qMin(prec + 1 + exponent(value), 8));
}

void unitSettings::loadSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    EUnit = static_cast<EUnits>(settings.value("EH/EUnit", 1).toInt());
    crossSectionUnit = static_cast<crossSectionUnits>(settings.value("EH/ProfUnit", 1).toInt());
    PMUnit = static_cast<PMUnits>(settings.value("EH/PMUnit", 1).toInt());
    prec = settings.value("EH/precision", 3).toInt();
    emit settingschanged();
}

void unitSettings::saveSettings()
{
    QSettings settings("clazzes.org", "Colin", this);
    settings.setValue("EH/EUnit", static_cast<int>(EUnit));
    settings.setValue("EH/ProfUnit", static_cast<int>(crossSectionUnit));
    settings.setValue("EH/PMUnit", static_cast<int>(PMUnit));
    settings.setValue("EH/precision", prec);
}

void unitSettings::setPMUnit(unitSettings::PMUnits unit)
{
    PMUnit = unit;
    emit settingschanged();
}

void unitSettings::setEUnit(unitSettings::EUnits unit)
{
    EUnit = unit;
    emit settingschanged();
}

void unitSettings::setCrossSectionUnit(unitSettings::crossSectionUnits unit)
{
    crossSectionUnit = unit;
    emit settingschanged();
}

void unitSettings::setPrecision(const int &p)
{
    prec = p;
    emit settingschanged();
}
