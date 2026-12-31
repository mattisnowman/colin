// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "cssettings.h"

#include <QSettings>

#include "colors.h"

static const int standardUnit = 1; // cm

csSettings::csSettings() :
    settingsModel(&colors::settings())
{
    setUnit(qBound(0, QSettings().value("unit", standardUnit).toInt(), int(unit::all().size()) - 1));
}

void csSettings::saveSettings() const
{
    QSettings().setValue("unit", unitIndex);
    colors::settings().saveSettings();
}

void csSettings::setUnit(int i)
{
    unitIndex = i;
    unit::current = unit::all()[i];
    emit changed();
}

QStringList csSettings::units() const
{
    QStringList names;
    for(const unit &u : unit::all())
        names.append(u.name);
    return names;
}

void csSettings::restoreOthers()
{
    setUnit(standardUnit);
}
