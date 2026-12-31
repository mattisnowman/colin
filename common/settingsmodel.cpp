// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "settingsmodel.h"

#include "svgicons.h"

settingsModel::settingsModel(colorSettings *colors) :
    colorSettings_(colors)
{
    connect(&appearance::instance(), &appearance::changed, this, &settingsModel::changed); // it has its own colors
}

void settingsModel::setScheme(int s)
{
    appearance::instance().setScheme(appearance::Scheme(s));
    emit changed();
}

void settingsModel::restore()
{
    appearance::instance().setScheme(appearance::System);
    paperSettings::instance().restore();
    colorSettings_->restore();
    restoreOthers();
    emit changed();
}

QVariantList settingsModel::colors() const
{
    QVariantList all;
    for(int i = 0; i < colorSettings_->entries().size(); i++)
    {
        all.append(QVariantMap{{"name", colorSettings_->entries()[i].name}, {"icon", svgIcons::colorIcon(colorSettings_->color(i))}, {"color", colorSettings_->color(i)}});
    }
    return all;
}

void settingsModel::setColor(int i, const QColor &color)
{
    colorSettings_->setColor(i, color);
    emit changed();
}
