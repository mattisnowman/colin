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

#ifndef COLINICONS_H
#define COLINICONS_H

#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QLinearGradient>
#include <QKeySequence>
#include <QStringList>
#include <functional>

#include "appearance.h"
#include "colin_namespace.h"
#include "wgv_bearing.h"
#include "viewportsettings.h"
#include "catcher.h"
#include "wgv_load.h"

class colinIcons
{
public:
    static colinIcons &instance()
    {
        if(!instance_)
            instance_ = new colinIcons();
        return *instance_;
    }

    //! Where the icons are: compiled into the program, see icons/icons.qrc.
    static const QString icondir_;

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

    QIcon icon(const Colin::Action &a) const;
    QIcon icon(const catcher::CatchCases &c) const;
    QIcon icon(const Colin::otherAction &a) const;
    QIcon icon(const wgv_load::form &f) const;
    QIcon icon(const wgv_bearing::bearings &b) const;
    QIcon icon(const Colin::Color &c) const;

    inline QIcon icon(const catcher::CatchCase &c) const { return icon(catcher::CatchCases(c)); }

    QPixmap icon(QString keyS) const;
    QPixmap icon(const QKeySequence &s) const;

    static inline QSize iconSize() { return QSize(24, 24); }

private:
    colinIcons() {}

    QBrush lightBrush(QLinearGradient &grad) const;
    QBrush darkBrush(QLinearGradient &grad) const;
    static colinIcons *instance_;
};

#endif // COLINICONS_H
