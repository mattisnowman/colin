// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef NODE_H
#define NODE_H

#include <QPointF>
#include <optional>
#include "support.h"

class Node final : public Element
{
public:
    Node() = default;
    Node(double _x, double _z) :
        X(_x), Z(_z) {}

    void select(bool s = true)
    {
        selec = s;
        if(bear)
            bear->select(s);
    }

    const inline double &x() const { return X; }
    const inline double &z() const { return Z; }

    const inline double &angle() const { return bear->angle(); }

    bool hasSupport() const { return bear.has_value(); }

    const inline Support &support() const { return *bear; }

    inline Support &support_editable() { return *bear; }

    void inline setX(double Xn) { X = Xn; }
    void inline setZ(double Zn) { Z = Zn; }

    void setSupport(const Support &bn) { bear = bn; }
    void removeSupport() { bear.reset(); }

    friend bool operator!=(Node const &one, Node const &sec)
    {
        if(one.x() != sec.x())
            return true;
        if(one.z() != sec.z())
            return true;
        if(one.support() != sec.support())
            return true;
        return false;
    }

    inline QPointF toQPointF() const { return QPointF(X, Z); }

private:
    double X = 0;
    double Z = 0;

    std::optional<Support> bear;
};

#endif // NODE_H
