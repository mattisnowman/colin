// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SECONDORDERBEAM_H
#define SECONDORDERBEAM_H

#include "solver.h"

/* The bending of a beam with a constant normal force N (tension > 0), exact:
 *
 *     EI * w'''' - N * w'' = q,   M = -EI * (w'' + kappa)
 *
 * The load q is linear from ql to qr, kappa is the curvature by a temperature.
 * The solutions are sin and cos for compression, sinh and cosh for tension. */
struct SecondOrderBeam
{
    SecondOrderBeam(const BeamProperties &beam, const double &N);

    // of a beam that is clamped at both ends, no structure can carry more
    static double criticalLoad(const BeamProperties &b) { return 4 * M_PI * M_PI * b.EI / (b.l * b.l); }

    // Q and M at the left and at the right end of the clamped beam
    std::array<double, 4> clampedForces(const double &ql, const double &qr, const double &kappa) const;

    double l, EI;
    double eps, N_EI;                              // l * sqrt(|N| / EI) and N / EI
    double factor33, factor36, factor23, factor22; // of k33, k36, k23 and k22, they are 4, 2, 6 and 12 without a normal force
    double momentAtZero, momentAtLoad;             // of a clamped beam / (q * l²), at the ends where a triangular load is 0 and q
};

class SecondOrderResult : public BeamResult
{
public:
    SecondOrderResult(const BeamProperties &b, const double &normalForce, const BeamEnds &ends, const BeamLoad &load);

    double N(const double &x) const override { return N_(x); }
    double Q(const double &x) const override { return Q_(x); }
    double M(const double &x) const override { return M_(x); }
    double u(const double &x) const override { return u_(x); }
    double phi(const double &x) const override { return phi_(x); }
    double w(const double &x) const override { return w_(x); }

    polynom<2> N_;
    polynom<3> u_;
    PolynomAndSine<2> Q_;
    PolynomAndSine<3> M_;
    PolynomAndSine<4> phi_;
    PolynomAndSine<5> w_;
};

#endif // SECONDORDERBEAM_H
