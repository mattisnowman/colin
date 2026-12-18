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

#ifndef WGV_PROFILE_H
#define WGV_PROFILE_H

#include <QtCore/QString>
#include <QtGui/QPolygon>
#include <QtGui/QPixmap>
#include <QtGui/QIcon>
#include <QtCore/QPointF>
#include <QtGui/QPainterPath>
#include <QtCore/QList>

class wgv_profile
{
public:
    wgv_profile() {}
    wgv_profile(const double &_A, const double &_I, const double &_h, const QString &_name)
    {
        a = _A;
        i = _I;
        height = _h;
        n = _name;
    }
    const inline double &A() const { return a; }
    const inline double &I() const { return i; }
    const inline double &h() const { return height; }
    const inline QString &name() const { return n; }

    inline void setName(const QString &name_) { n = name_; }
    inline void setA(const double &A_) { a = A_; }
    inline void setI(const double &I_) { i = I_; }
    inline void setH(const double &h_) { height = h_; }

    friend bool operator!=(wgv_profile const &one, wgv_profile const &sec)
    {
        if(one.A() != sec.A())
            return true;
        if(one.I() != sec.I())
            return true;
        if(one.h() != sec.h())
            return true;
        return false;
    }
    friend bool operator==(wgv_profile const &one, wgv_profile const &sec)
    {
        return !(one != sec);
    }

private:
    double a;
    double i;
    double height;
    QString n;
};

#endif // WGV_PROFILE_H
