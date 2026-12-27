// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
