// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLORSETTINGS_H
#define COLORSETTINGS_H

#include <QColor>
#include <QList>

#include "appearance.h"

/* The colors of the drawing that the user can change. The light and the dark mode have their own ones */
class colorSettings
{
public:
    struct entry
    {
        QString key; // never translated, the color is saved with it
        QString name;
        QRgb light, dark;
    };

    explicit colorSettings(const QList<entry> &entries);
    const QList<entry> &entries() const { return entries_; }
    const QColor &color(int i, bool dark = appearance::isDark()) const { return colors[dark].at(i); }
    void setColor(int i, const QColor &color) { colors[appearance::isDark()][i] = color; } // only for the visible mode

    void restore();
    void saveSettings() const; // only the changed ones

private:
    static QString settingsKey(const entry &e, bool dark) { return (dark ? "colorsDark/" : "colors/") + e.key; }

    const QList<entry> entries_;
    QList<QColor> colors[2]; // light, dark
};

#endif // COLORSETTINGS_H
