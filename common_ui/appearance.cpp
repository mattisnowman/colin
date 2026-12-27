// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
    QStyleHints *hints = QGuiApplication::styleHints();

    // what the system looks like
    QGuiApplication::setPalette(QPalette());
    hints->setColorScheme(Qt::ColorScheme::Unknown);

    if(scheme_ != System)
    {
        const Qt::ColorScheme wanted = scheme_ == Dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light;
        if(hints->colorScheme() != wanted)
        {
            // Qt has its own colors for the mode the system does not use,
            // keep at least the accent color of the system
            const QPalette system = QGuiApplication::palette();
            QPalette accent;
            for(QPalette::ColorGroup group : {QPalette::Active, QPalette::Inactive})
            {
                accent.setColor(group, QPalette::Highlight, system.color(group, QPalette::Highlight));
                accent.setColor(group, QPalette::HighlightedText, system.color(group, QPalette::HighlightedText));
                // the theme of the system only knows Highlight
                accent.setColor(group, QPalette::Accent, system.color(group, QPalette::Highlight));
            }
            QGuiApplication::setPalette(accent);
        }
        hints->setColorScheme(wanted);
    }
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
