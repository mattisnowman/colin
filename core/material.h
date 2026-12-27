// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
