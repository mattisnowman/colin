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

#ifndef COMBINATION_H
#define COMBINATION_H

#include <QString>
#include <QList>

#include "element.h"

/* combined load set: a load combination, sum of basic load sets times factor */
class Combination final : public Element
{
public:
    Combination() {}
    explicit Combination(const QString &name) :
        _name(name) {}

    inline int count() const { return _loadSets.size(); }
    inline const int &loadSet(const int &i) const { return _loadSets.at(i).loadSet; }
    inline const double &fac(const int &i) const { return _loadSets.at(i).fac; }
    const QString &name() const { return _name; }

    double facOfLoadSet(const int &loadSetI) const
    {
        double f = 0;
        for(int i = 0; i < count(); i++)
            if(loadSet(i) == loadSetI)
                f += fac(i);
        return f;
    }
    bool contains(const int &loadSetI) const
    {
        for(int i = 0; i < count(); i++)
            if(loadSet(i) == loadSetI)
                return true;
        return false;
    }

    void setName(const QString &name) { _name = name; }
    void addLoadSet(const int &loadSetI, const double &fac) { _loadSets.append(loadSetFactor(loadSetI, fac)); }
    void removeLoadSet(const int &i) { _loadSets.removeAt(i); }
    void setFac(const int &i, const double &fac) { _loadSets[i].fac = fac; }
    void setLoadSet(const int &i, const int &loadSetI) { _loadSets[i].loadSet = loadSetI; }

private:
    struct loadSetFactor
    {
        loadSetFactor(const int &b, const double &f) :
            loadSet(b), fac(f) {}
        int loadSet;
        double fac;
    };

    QString _name;
    QList<loadSetFactor> _loadSets;
};

#endif // COMBINATION_H
