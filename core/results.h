// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RESULTS_H
#define RESULTS_H

#include <array>
#include <cmath>
#include <memory>
#include <vector>
#include <QHash>
#include <QList>
#include <QMap>
#include <QStringList>
#include <QVector>
#include "polynom.h"

/* results of one load combination, see Structure::setActiveCombination() */

class NodeResult
{
public:
    double u, w, phi;  // displacements
    double ax, az, am; // support reactions
};

// both ends of a beam in its own coordinate system: s = k * v + s0
struct BeamEnds
{
    double v[6];
    double s0[6];
    double s[6];
};

/* The internal forces and displacements along a beam, see FirstOrderResult and
 * SecondOrderResult */
class BeamResult
{
public:
    explicit BeamResult(const BeamEnds &ends) :
        ends(ends) {}
    virtual ~BeamResult() = default;

    virtual double N(const double &x) const = 0;
    virtual double Q(const double &x) const = 0;
    virtual double M(const double &x) const = 0;
    virtual double u(const double &x) const = 0;
    virtual double phi(const double &x) const = 0;
    virtual double w(const double &x) const = 0;

    using function = double (BeamResult::*)(const double &x) const;
    // the biggest absolute value of N, Q or M between 0 and l
    double maxAbs(function f, const QList<double> &extremes, const double &l) const
    {
        double m = qMax(fabs((this->*f)(0)), fabs((this->*f)(l)));
        for(const double &x : extremes)
            if(x > 0 && x < l)
                m = qMax(m, fabs((this->*f)(x)));
        return m;
    }

    BeamEnds ends;
    QList<double> extremesN, extremesQ, extremesM; // where there is a maximum or a minimum, also outside of the beam
};

class FirstOrderResult : public BeamResult
{
public:
    using BeamResult::BeamResult;

    double N(const double &x) const override { return N_(x); }
    double Q(const double &x) const override { return Q_(x); }
    double M(const double &x) const override { return M_(x); }
    double u(const double &x) const override { return u_(x); }
    double phi(const double &x) const override { return phi_(x); }
    double w(const double &x) const override { return w_(x); }

    polynom<2> N_, Q_;
    polynom<3> M_, u_;
    polynom<4> phi_;
    polynom<5> w_;
};

class Result
{
public:
    QVector<NodeResult> nodes;
    QVector<std::shared_ptr<const BeamResult>> beams;

    // in the order of Steps::dofs: K * u = p + r
    std::vector<double> u;
    std::vector<double> p;
    std::vector<double> r; // reactions, 0 for the free DOFs

    // the biggest absolute values
    double mMax = 0;
    double pMax = 0;
    double uMax = 0;
};

// the smallest and the biggest value of several combinations
std::pair<double, double> range(const QList<const Result *> &results, const auto &value)
{
    double min = value(*results.first()), max = min;
    for(const Result *r : results)
    {
        min = qMin(min, value(*r));
        max = qMax(max, value(*r));
    }
    return {min, max};
}

/* what the solver calculates on the way, in first-order theory the same for all combinations */

// a degree of freedom of a node, or of the end of a beam in the beam's coordinate system
class Dof
{
public:
    int node;      // -1 for the end of a beam
    int beam;      // -1 for a node
    int direction; // u, w, phi. For a beam it is a Beam::position

    bool operator==(const Dof &) const = default;

    // of its displacement, or of the force in this direction
    QString symbol(const bool &force = false) const
    {
        const int d = direction % 3;
        if(!force)
            return QStringList{"u", "w", QChar(0x03C6)}.at(d);
        return QStringList{beam < 0 ? "F" : "N", beam < 0 ? "F" : "Q", "M"}.at(d);
    }
    QString index(const bool &force = false) const
    {
        if(beam >= 0)
            return direction < 3 ? "l" : "r";
        return (force ? QStringList{"x", "z", ""}.at(direction) : QString()) + QString::number(node);
    }
};

class BeamSteps
{
public:
    double k[6][6];    // stiffness in the beam's coordinate system
    double A[6][12];   // v = A * (DOFs of the beam)
    double Ke[12][12]; // A^T * k * A
    double Ks[12][12]; // the springs of the joints and what N does in a shear hinge
    int dof[12];       // position in K: left node, right node, joints. -1 if there is no joint
};

class Steps
{
public:
    std::vector<Dof> dofs; // in the order of K, first the free ones
    int free_n = 0;
    bool solved = false; // there are no results without it
    int movable = -1;    // the first one without any resistance, if it is not solved
    std::vector<BeamSteps> beams;
    std::vector<double> axial;                    // the normal force of each beam in second-order theory, taken from first-order theory
    static constexpr int maxAlphaCr = 100;        // the search ends there
    double alphaCr = INFINITY;                    // the structure buckles with the loads times this factor, infinite above the maximum and if another combination buckles first
    std::vector<QHash<int, double>> K;            // the rows without their zeros
    double roundingError = 0;                     // of the elements of K
    std::vector<QMap<int, double>> loads;         // the rows of p of every load, in the order of Structure::loadsAndWeight()
    std::vector<QMap<int, double>> displacements; // the same for the forced ones of the supports, also behind their springs
    std::vector<std::array<double, 6>> clamped;   // the forces of every load at the ends of its beam, if they are clamped: N, Q and M

    bool buckles() const { return alphaCr <= 1; }
    double normalForce(const int &beam) const { return axial.empty() ? 0 : axial[beam]; } // that changes its stiffness
};

// 0 if only a rounding error is left of numbers of this size
inline double withoutNoise(const double &value, const double &size)
{
    return fabs(value) <= 1e-12 * size ? 0 : value;
}

#endif // RESULTS_H
