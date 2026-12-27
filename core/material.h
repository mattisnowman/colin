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

#ifndef MATERIAL_H
#define MATERIAL_H

#include <QString>
#include <QIcon>

class Material
{
public:
    Material() {}
    Material(const double &_E, const double &_alphaT, const double &_rho, const QString &_name)
    {
        e = _E;
        at = _alphaT;
        r = _rho;
        n = _name;
    }

    const double &E() const { return e; }
    const double &alphaT() const { return at; }
    const double &rho() const { return r; } // density
    const QString &name() const { return n; }

    void setName(const QString &_name) { n = _name; }

    // everything but the name
    bool operator==(const Material &other) const { return e == other.e && at == other.at && r == other.r; }

private:
    double e;
    double at;
    double r;
    QString n;
};

#endif // MATERIAL_H
