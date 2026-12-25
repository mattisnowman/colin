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

#ifndef WGV_LOAD_H
#define WGV_LOAD_H

#include <array>
#include <cmath>
#include <QLineF>
#include <QPointF>
#include <QPolygonF>
#include "wgv_element.h"

class wgv_load final : public wgv_element
{
public:
    enum class form
    {
        nodeLoad = 0,
        moment = 1,
        uniformlyDistibutedLoad = 2,
        increasingLinearLoad = 3,
        decreasingLinearLoad = 4,
        tempChange = 5,
        tempDiffrence = 6,
        doubleLoadLeft = 7,
        doubleLoadRight = 8,
        doubleMomentLeft = 9,
        doubleMomentRight = 10,
        forcedDisplacement = 11, // of a support in m, in Px and Pz
        forcedRotation = 12,     // in rad, in M
    };
    using enum form;
    enum component
    {
        X,
        Z,
        Phi
    };

    wgv_load()
    {
        _Px = 0;
        _Pz = 0;
        _M = 0;
        _at = -1;
        _set = -1;
    }
    wgv_load(const form &typn, const int &atn, const double &Pxn, const double &Pzn, const double &Mn, const int &setn = -1)
    {
        _typ = typn;
        _at = atn;
        _Px = Pxn;
        _Pz = Pzn;
        _M = Mn;
        _set = setn;
    }

    const form &typ() const { return _typ; }
    const double &Px() const { return _Px; }
    const double &Pz() const { return _Pz; }
    const double &M() const { return _M; }
    const int &at() const { return _at; }
    const int &set() const { return _set; } // basic load set, -1 for none
    const QPolygonF &shape() const { return _shape; }
    double value(const component &c) const { return c == X ? _Px : (c == Z ? _Pz : _M); }
    std::array<double, 3> turned(const double &angle) const // in the directions of a beam or a support
    {
        const double c = cos(angle), s = sin(angle);
        return {c * _Px + s * _Pz, -s * _Px + c * _Pz, _M};
    }
    bool has(const component &c) const // the others are not used
    {
        switch(_typ)
        {
        case moment:
        case doubleMomentLeft:
        case doubleMomentRight:
        case forcedRotation:
            return c == Phi;
        case tempChange:
            return c == X;
        case tempDiffrence:
            return c == Z;
        default:
            return c != Phi;
        }
    }
    bool isOnBeam() const { return !(_typ == nodeLoad || _typ == moment || isDisplacement()); }
    bool isDisplacement() const { return _typ == forcedDisplacement || _typ == forcedRotation; }
    bool isDistributed() const { return _typ == uniformlyDistibutedLoad || _typ == increasingLinearLoad || _typ == decreasingLinearLoad; }
    bool isDouble() const { return isLeft() || _typ == doubleLoadRight || _typ == doubleMomentRight; }
    bool isLeft() const { return _typ == doubleLoadLeft || _typ == doubleMomentLeft; } // the end of a double load
    bool isTemperature() const { return _typ == tempChange || _typ == tempDiffrence; }

    void setPx(const double &Pxn) { _Px = Pxn; }
    void setPz(const double &Pzn) { _Pz = Pzn; }
    void setP(const QPointF &P)
    {
        setPx(P.x());
        setPz(P.y());
    }
    void setM(const double &Mn) { _M = Mn; }
    void setValue(const component &c, const double &v) { (c == X ? _Px : (c == Z ? _Pz : _M)) = v; }
    void setTyp(const form &typn) { _typ = typn; }
    void setBeam(const int &atn) { _at = atn; }
    void setShape(const QPolygonF &shapen) { _shape = shapen; }
    void setSet(const int &setn) { _set = setn; }

    double p(const double &xi) const
    {
        switch(_typ)
        {
        case wgv_load::uniformlyDistibutedLoad:
            return (1);
        case wgv_load::increasingLinearLoad:
            return (xi);
        case wgv_load::decreasingLinearLoad:
            return (1 - xi);
        default:
            return (0);
        }
    }
    double angle() const { return atan2(_Px, _Pz); }

    // outline of a distributed load, line is its beam or the load below it
    QPolygonF outline(const QLineF &line, const double &scale) const
    {
        const QPointF P = QPointF(_Px, _Pz) * scale;
        return QPolygonF({line.p1(), line.p1() - P * p(0), line.p2() - P * p(1), line.p2()});
    }
    // the handle to edit a load with the mouse, null without a shape
    QPointF hotSpot() const
    {
        if(_typ == uniformlyDistibutedLoad)
            return _shape.value(1) / 2 + _shape.value(2) / 2;
        return _shape.value(_typ == increasingLinearLoad ? 2 : 1);
    }

private:
    form _typ;
    double _Px;
    double _Pz;
    double _M;
    int _at;
    int _set;
    QPolygonF _shape;
};

#endif // WGV_LOAD_H
