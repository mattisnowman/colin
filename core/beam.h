// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef BEAM_H
#define BEAM_H

#include <cmath>
#include <QLineF>
#include <QRectF>
#include <QTransform>
#include "node.h"
#include "library.h"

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

    Structure *par;
};

#endif // BEAM_H
