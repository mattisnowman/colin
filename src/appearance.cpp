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

#include "appearance.h"

#include <QGuiApplication>
#include <QPalette>
#include <QSettings>
#include <QStyleHints>

appearance *appearance::instance_ = 0;
std::atomic<bool> appearance::dark(false);

static const char *const names[] = {"system", "light", "dark"}; // in the settings

appearance &appearance::instance()
{
    if(!instance_)
        instance_ = new appearance();
    return *instance_;
}

appearance::appearance() :
    QObject()
{
    scheme_ = System;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged,
            this, &appearance::actualize);
#endif
}

bool appearance::canSwitch()
{
    return QT_VERSION >= QT_VERSION_CHECK(6, 8, 0);
}

void appearance::loadSettings()
{
    QSettings settings("clazzes.org", "Colin");
    const QString name = settings.value("appearance", names[System]).toString();
    scheme_ = System;
    for(Scheme s : {Light, Dark})
        if(name == names[s])
            scheme_ = s;
    apply();
}

void appearance::setScheme(Scheme s)
{
    scheme_ = s;
    QSettings("clazzes.org", "Colin").setValue("appearance", names[s]);
    apply();
}

void appearance::apply()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    const Qt::ColorScheme schemes[] = {Qt::ColorScheme::Unknown, Qt::ColorScheme::Light, Qt::ColorScheme::Dark};
    QGuiApplication::styleHints()->setColorScheme(schemes[scheme_]);
#endif
    actualize();
}

void appearance::actualize()
{
    bool now = QGuiApplication::palette().color(QPalette::Window).lightness() < 128;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    const Qt::ColorScheme system = QGuiApplication::styleHints()->colorScheme();
    if(system != Qt::ColorScheme::Unknown)
        now = system == Qt::ColorScheme::Dark;
#endif
    if(now == dark)
        return;
    dark = now;
    emit changed();
}
