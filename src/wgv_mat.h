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

#ifndef WGV_MAT_H
#define WGV_MAT_H

#include <QtCore/QString>
#include <QtGui/QIcon>

class wgv_mat
{
public:
    wgv_mat() {}
    wgv_mat(const double &_E, const double &_alphaT, const QString &_name)
    {
        e = _E;
        at = _alphaT;
        n = _name;
    }

    const double &E() const { return e; }
    const double &alphaT() const { return at; }
    const QString &name() const { return n; }

    void setE(const double &_E) { e = _E; }
    void setAlphaT(const double &_alphaT) { at = _alphaT; }
    void setName(const QString &_name) { n = _name; }

    friend bool operator!=(wgv_mat const &one, wgv_mat const &sec)
    {
        if(one.E() != sec.E())
            return true;
        if(one.alphaT() != sec.alphaT())
            return true;
        return false;
    }
    friend bool operator==(wgv_mat const &one, wgv_mat const &sec)
    {
        return !(one != sec);
    }

private:
    double e;
    double at;
    QString n;
};

#endif // WGV_MAT_H
