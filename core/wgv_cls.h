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

#ifndef WGV_CLS_H
#define WGV_CLS_H

#include <QString>
#include <QList>

#include "wgv_element.h"

/* combined load set: a load combination, sum of basic load sets times factor */
class wgv_cls final : public wgv_element
{
public:
    wgv_cls() {}
    explicit wgv_cls(const QString &name) :
        _name(name) {}

    inline int count() const { return _bls.size(); }
    inline const int &bls(const int &i) const { return _bls.at(i).bls; }
    inline const double &fac(const int &i) const { return _bls.at(i).fac; }
    const QString &name() const { return _name; }

    double facOfBLS(const int &blsi) const
    {
        double f = 0;
        for(int i = 0; i < count(); i++)
            if(bls(i) == blsi)
                f += fac(i);
        return f;
    }
    bool contains(const int &blsi) const
    {
        for(int i = 0; i < count(); i++)
            if(bls(i) == blsi)
                return true;
        return false;
    }

    void setName(const QString &name) { _name = name; }
    void addBLS(const int &blsi, const double &fac) { _bls.append(bls_fac(blsi, fac)); }
    void removeBLS(const int &i) { _bls.removeAt(i); }
    void setFac(const int &i, const double &fac) { _bls[i].fac = fac; }
    void setBLS(const int &i, const int &blsi) { _bls[i].bls = blsi; }

private:
    struct bls_fac
    {
        bls_fac(const int &b, const double &f) :
            bls(b), fac(f) {}
        int bls;
        double fac;
    };

    QString _name;
    QList<bls_fac> _bls;
};

#endif // WGV_CLS_H
