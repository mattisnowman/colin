// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CROSSSECTION_H
#define CROSSSECTION_H

#include <QString>
#include <QPixmap>
#include <QIcon>
#include <QPointF>
#include <QPainterPath>
#include <QList>

class CrossSection
{
public:
    CrossSection() {}
    CrossSection(const double &_A, const double &_I, const double &_h, const QString &_name)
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

    // everything but the name
    bool operator==(const CrossSection &other) const { return a == other.a && i == other.i && height == other.height; }

private:
    double a;
    double i;
    double height;
    QString n;
};

#endif // CROSSSECTION_H
