// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SECONDORDERSOLVER_H
#define SECONDORDERSOLVER_H

#include "solver.h"

/* The equilibrium of the displaced structure: a normal force changes the
 * stiffness of a beam, see SecondOrderBeam. The normal forces are the ones of
 * first-order theory, so every combination has its own stiffness matrix and is
 * solved once more. */
class SecondOrderSolver : public Solver
{
    Q_OBJECT
public:
    using Solver::Solver;
    ~SecondOrderSolver();

private:
    void calculateAll() override;
    BeamStiffness beamStiffness(const int &n, const Steps &steps) const override;
    void addHinges(const int &n, const Steps &steps, double Ks[12][12]) const override;
    std::array<double, 6> clampedForces(const Load &ld, const Steps &steps) const override;
    std::shared_ptr<const BeamResult> beamResult(const int &n, const BeamEnds &ends, const BeamLoad &load, const Steps &steps) const override;

    double criticalFactor(const std::vector<double> &N, const double &limit) const;
};

// with the theory that is set in the file
Solver *newSolver(Structure *tw);

#endif // SECONDORDERSOLVER_H
