// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colorsettings.h"

#include <QSettings>

colorSettings::colorSettings(const QList<entry> &entries) :
    entries_(entries)
{
    restore();
    const QSettings settings;
    for(bool dark : {false, true})
        for(int i = 0; i < entries.size(); i++)
        {
            const QColor saved = settings.value(settingsKey(entries.at(i), dark)).value<QColor>();
            if(saved.isValid())
                colors[dark][i] = saved;
        }
}

void colorSettings::restore()
{
    for(bool dark : {false, true})
    {
        colors[dark].clear();
        for(const entry &e : entries_)
            colors[dark].append(QColor(dark ? e.dark : e.light));
    }
}

void colorSettings::saveSettings() const
{
    QSettings settings;
    for(bool dark : {false, true})
        for(int i = 0; i < entries_.size(); i++)
        {
            const entry &e = entries_.at(i);
            if(color(i, dark) == QColor(dark ? e.dark : e.light))
                settings.remove(settingsKey(e, dark));
            else
                settings.setValue(settingsKey(e, dark), color(i, dark));
        }
}
