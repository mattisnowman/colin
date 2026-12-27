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

#ifndef BEAM_H
#define BEAM_H

#include <cmath>
#include <QRectF>
#include "node.h"
#include "library.h"
#include "polynom.h"

class Structure;

class Beam final : public Element
{
    friend class Solver;

public:
    enum position
    {
        Nl = 0,
        Ql = 1,
        Ml = 2,
        Nr = 3,
        Qr = 4,
        Mr = 5
    };

    Beam() { dirty = true; }
    Beam(Structure *parent);
    Beam(Structure *parent, int leftN, int rightN, int material, int qS);
    Beam(const Beam &other);
    Beam &operator=(const Beam &other);
    Beam(Beam &&other) = default;
    Beam &operator=(Beam &&other) = default;

    QTransform transform() const;
    inline QPointF middleP() const { return leftNode().toQPointF() / 2 + rightNode().toQPointF() / 2; }
    const inline int &leftNodeI() const { return node_l; }
    const inline int &rightNodeI() const { return node_r; }
    const Node &leftNode() const;
    const Node &rightNode() const;

    const inline QRectF boundingRect() const { return QRectF(leftNode().toQPointF(),
                                                             rightNode().toQPointF()); }
    const inline QLineF toQLineF() const { return QLineF(leftNode().toQPointF(),
                                                         rightNode().toQPointF()); }

    const inline Material &material() const { return LIB.material(mt); }
    const inline CrossSection &crossSection() const { return LIB.crossSection(qs); }
    const inline int &materialI() const { return mt; }
    const inline int &crossSectionI() const { return qs; }

    const inline double &E() const { return LIB.material(mt).E(); }
    const inline double &aT() const { return LIB.material(mt).alphaT(); }
    const inline double &I() const { return LIB.crossSection(qs).I(); }
    const inline double &A() const { return LIB.crossSection(qs).A(); }

    const double &angle() const;
    const double &l() const;

    const inline bool &joint(const int &pos) const { return gel[pos]; }
    const inline double &spring(const int &pos) const { return spr[pos]; }
    inline bool hasSpring(const int &pos) const { return spr[pos] != 0 ? true : false; }

    void setLeftNode(const int &ln)
    {
        node_l = ln;
        setDirty();
    }
    void setRightNode(const int &rn)
    {
        node_r = rn;
        setDirty();
    }
    void setCrossSection(const int &nr) { qs = nr; }
    void setMaterial(const int &nr) { mt = nr; }

    void setJoint(const int &pos, const bool &thereIsAJoint);
    void setSpring(const int &pos, const double &c_f);

    inline double N(const double &x) const { return _N(x); }
    inline double Q(const double &x) const { return _Q(x); }
    inline double M(const double &x) const { return _M(x); }
    inline double u(const double &x) const { return _u(x); }
    inline double phi(const double &x) const { return _p(x); }
    inline double w(const double &x) const { return _w(x); }

    inline polynom<2> &N() { return _N; }
    inline polynom<2> &Q() { return _Q; }
    inline polynom<3> &M() { return _M; }

    inline polynom<3> &u() { return _u; }
    inline polynom<4> &phi() { return _p; }
    inline polynom<5> &w() { return _w; }

    const inline polynom<2> &Nconst() const { return _N; }
    const inline polynom<2> &Qconst() const { return _Q; }
    const inline polynom<3> &Mconst() const { return _M; }

    const inline polynom<3> &uconst() const { return _u; }
    const inline polynom<4> &phiconst() const { return _p; }
    const inline polynom<5> &wconst() const { return _w; }

    double k11() const { return (E() * A() / l()); }
    double k22() const { return (12 * E() * I() / (l() * l() * l())); }
    double k23() const { return (6 * E() * I() / (l() * l())); }
    double k33() const { return (4 * E() * I() / l()); }
    double k36() const { return (2 * E() * I() / l()); }

    void inline setDirty() const { dirty = true; }
    void inline setParent(Structure *tw) { par = tw; }

private:
    void calcLen() const;

    int node_l;
    int node_r;
    int mt;
    int qs;
    bool gel[6];
    double spr[6];

    mutable double len;
    mutable double alp;

    mutable bool dirty;

    polynom<2> _N;
    polynom<2> _Q;
    polynom<3> _M;

    polynom<3> _u;
    polynom<4> _p;
    polynom<5> _w;

    Structure *par;
};

#endif // BEAM_H
