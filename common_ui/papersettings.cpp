// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "papersettings.h"

#include <QSettings>

static const bool standardSerif = true;
static const int standardSize = 100, standardSpacing = 8;

paperSettings &paperSettings::instance()
{
    static paperSettings *const instance = new paperSettings();
    return *instance;
}

paperSettings::paperSettings()
{
    const QSettings settings;
    serif_ = settings.value("notebook/serif", standardSerif).toBool();
    textSize_ = settings.value("notebook/size", standardSize).toInt();
    spacing_ = settings.value("notebook/spacing", standardSpacing).toInt();
}

QFont paperSettings::font() const
{
    return font(QFont().pointSizeF() * textSize_ / 100 * (serif_ ? 1.15 : 1));
}

QFont paperSettings::font(double points) const
{
    QFont f;
    if(serif_)
    {
        f.setFamilies({"STIX Two Text", "STIX", "Cambria", "Times New Roman", "DejaVu Serif"});
        f.setStyleHint(QFont::Serif);
    }
    f.setPointSizeF(points);
    return f;
}

void paperSettings::setSerif(bool on)
{
    serif_ = on;
    emit changed();
}

void paperSettings::setTextSize(int percent)
{
    textSize_ = percent;
    emit changed();
}

void paperSettings::setSpacing(int s)
{
    spacing_ = s;
    emit changed();
}

void paperSettings::restore()
{
    serif_ = standardSerif;
    textSize_ = standardSize;
    spacing_ = standardSpacing;
    emit changed();
}

void paperSettings::saveSettings() const
{
    QSettings settings;
    settings.setValue("notebook/serif", serif_);
    settings.setValue("notebook/size", textSize_);
    settings.setValue("notebook/spacing", spacing_);
}
