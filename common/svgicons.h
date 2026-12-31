// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SVGICONS_H
#define SVGICONS_H

#include <QIcon>
#include <QKeySequence>

#include "appearance.h"

/* Draws the icons in the resources of the program, see icons/icons.qrc. They have names,
 * QML takes them from the iconProvider */
class svgIcons
{
public:
    //! The file of an SVG icon: dark artwork for light backgrounds or
    //! light artwork for dark backgrounds.
    static QString svg(const QString &name, bool darkArt = true);
    //! A square icon for the light or dark mode, half transparent if it is off. Below 40 pixels it is drawn
    //! from the heavier drawing in small/. Without a name it is empty.
    static QImage image(const QString &name, int size, bool darkArt, bool isOff = false);
    //! The same for the current mode, e.g. for a cursor
    static QPixmap pixmap(const QString &name, int size, qreal pixelRatio = 1);
    //! The name of an icon that only has a color
    static QString colorIcon(const QColor &color);
    //! The icon of the program for the panel of the desktop. It is on a light tile,
    //! because the color of the panel is not known.
    static QIcon windowIcon(const QString &name);
    //! A key with its name on it
    static QPixmap key(const QString &name);
    //! The keys of a shortcut
    static QPixmap keys(const QKeySequence &s);

    static QSize iconSize() { return QSize(24, 24); }
};

#endif // SVGICONS_H
