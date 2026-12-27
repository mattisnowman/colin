// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SVGICONS_H
#define SVGICONS_H

#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <functional>

#include "appearance.h"

/* Draws the icons in the resources of the program, see icons/icons.qrc */
class svgIcons
{
public:
    //! The file of an SVG icon: dark artwork for light backgrounds or
    //! light artwork for dark backgrounds.
    static QString svg(const QString &name, bool darkArt = true);
    //! An SVG icon, its On state is in the file name_on if there is one. The artwork
    //! follows the light and dark mode. Below 40 device pixels it is drawn
    //! from the heavier drawing in small/.
    static QIcon svgIcon(const QString &name);
    //! An SVG icon rendered for a size x size area of the screen.
    static QPixmap pixmap(const QString &name, bool darkArt = !appearance::isDark(), int size = 64);
    //! Shows pixmap() in label, again whenever the artwork changes.
    static void showPixmap(QLabel *label, const std::function<QPixmap()> &pixmap);
    //! A key with its name on it
    static QPixmap key(const QString &name);
    //! The keys of a shortcut
    static QPixmap keys(const QKeySequence &s);

    static QSize iconSize() { return QSize(24, 24); }
};

#endif // SVGICONS_H
