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
