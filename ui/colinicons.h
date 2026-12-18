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

#define icondir colinIcons::icondir_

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
    //! An SVG icon, with onName (if given) for its On state. The artwork
    //! follows the light and dark mode. Below 40 device pixels it is drawn
    //! from the heavier drawing in small/.
    static QIcon svgIcon(const QString &name, const QString &onName = QString());
    //! An SVG icon rendered for a size x size area of the screen.
    static QPixmap pixmap(const QString &name, bool darkArt = !appearance::isDark(), int size = 64);
    //! Shows pixmap() in label, again whenever the artwork changes.
    static void showPixmap(QLabel *label, const std::function<QPixmap()> &pixmap);

    const QIcon &icon(const Colin::Actions &a) const;
    const QIcon &icon(const catcher::CatchCases &c) const;
    const QIcon &icon(const Colin::otherAction &a) const;
    const QIcon &icon(const wgv_load::form &f) const;
    const QIcon &icon(const wgv_bearing::bearings &b) const;
    QIcon icon(const Colin::Color &c) const;

    inline const QIcon &icon(const Colin::Action &a) const { return icon(Colin::Actions(a)); }
    inline const QIcon &icon(const catcher::CatchCase &c) const { return icon(catcher::CatchCases(c)); }

    QPixmap icon(QString keyS) const;
    QPixmap icon(const QKeySequence &s) const;

    static inline QSize iconSize() { return QSize(24, 24); }

private:
    colinIcons() { load(); }

    QBrush lightBrush(QLinearGradient &grad) const;
    QBrush darkBrush(QLinearGradient &grad) const;
    void load();
    static colinIcons *instance_;
    QIcon node,
        beam,
        bearingH,
        bearingV,
        bearingM,
        bearingHV,
        bearingHM,
        bearingVM,
        bearingHVM,
        jointM,
        jointN,
        jointQ,
        jointR,
        loadN,
        moment,
        loadU,
        loadD,
        loadI,
        temp,
        tempDiff,
        tempChange,
        doubleL,
        cross,
        plus,
        gridI,
        catcher,
        undo,
        redo,
        copy,
        paste,
        cut,
        select,
        move,
        calc,
        window,
        windows,
        zoom,
        zoomall,
        zoomin,
        zoomout,
        zoomrect,
        zoomsel,
        open,
        save,
        settings,
        crossing,
        middle,
        ortho_g,
        ortho_l,
        spring,
        mat,
        prof,
        ok;

    QPixmap key,
        key_dark;

    QIcon placeholder;
};

#endif // COLINICONS_H
