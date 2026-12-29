// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "secondorderbeam.h"

SecondOrderBeam::SecondOrderBeam(const Beam &beam, const double &N) :
    l(beam.l()), EI(beam.E() * beam.I())
{
    EI = qMax(EI, fabs(N) * l * l / (500 * 500)); // it is almost a rope, sinh would be infinite
    // for smaller ones only rounding errors would be left. The error is below 0.001 %, the equilibrium is still exact
    eps = qMax(0.01, l * sqrt(fabs(N) / EI));
    const int sign = N < 0 ? -1 : 1;
    N_EI = sign * eps * eps / l / l;

    const double sine = N < 0 ? sin(eps) : sinh(eps), cosine = N < 0 ? cos(eps) : cosh(eps);
    const double D = 2 * (1 - cosine) + sign * eps * sine;
    factor33 = sign * eps * (eps * cosine - sine) / D;
    factor36 = sign * eps * (sine - eps) / D;
    momentAtZero = sign * (factor33 - 2 * factor36) / (6 * eps * eps);
    factor23 = factor33 + factor36;
    factor22 = 2 * factor23 + N * l * l / EI;
    momentAtLoad = 1 / (2 * factor23) - momentAtZero;
}

std::array<double, 4> SecondOrderBeam::clampedForces(const double &ql, const double &qr, const double &kappa) const
{
    const double M0 = -(momentAtLoad * ql + momentAtZero * qr) * l * l - EI * kappa;
    const double Ml = -(momentAtZero * ql + momentAtLoad * qr) * l * l - EI * kappa;
    return {-(Ml - M0) / l - l * (2 * ql + qr) / 6, -M0,
            (Ml - M0) / l - l * (ql + 2 * qr) / 6, Ml};
}

SecondOrderResult::SecondOrderResult(const Beam &b, const double &normalForce, const BeamEnds &ends, const BeamLoad &load) :
    BeamResult(ends)
{
    // as in first-order theory
    N_ = load.px * DiffOp::dx * (-1) + -ends.s[0];
    u_ = (N_ * DiffOp::dx / (b.E() * b.A()) + ends.v[0]) + polynom<3>(0, 0, load.dT * b.aT(), 0);

    const SecondOrderBeam beam(b, normalForce);
    const double EI = beam.EI, l = beam.l, N_EI = beam.N_EI, N = N_EI * EI, kappa = load.dTz * b.aT();

    // M'' = N_EI * (M + EI * kappa) - q
    const double sine = N_EI < 0 ? sin(beam.eps) : sinh(beam.eps);
    const polynom<1> rest = load.pz * (1 / N_EI) + -EI * kappa;
    const double left = -ends.s[2] - rest(0), right = ends.s[5] - rest(l);
    M_ = {rest, left / sine, right / sine, N_EI, l};
    Q_ = M_ / DiffOp::dx;

    // N * w'' = -M'' - q
    const double w0 = ends.v[1] + left / N, wl = ends.v[4] + right / N;
    polynom<3> p = load.pz * DiffOp::dx * DiffOp::dx * (-1 / N);
    p.a[1] = (wl - w0 - p(l)) / l;
    p.a[0] = w0;
    w_ = {p, -M_.amplitudeLeft / N, -M_.amplitudeRight / N, N_EI, l};
    phi_ = w_ / DiffOp::dx;

    N_.calcMax();
    extremesN = {N_.max(0)};
    extremesM = Q_.zeros();
    extremesQ = (Q_ / DiffOp::dx).zeros();
}
