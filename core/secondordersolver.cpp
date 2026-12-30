// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "secondordersolver.h"

#include "secondorderbeam.h"

Solver *newSolver(Structure *tw)
{
    return tw->isSecondOrder() ? new SecondOrderSolver(tw) : new Solver(tw);
}

SecondOrderSolver::~SecondOrderSolver()
{
    stop(); // the thread uses the members of this class
}

void SecondOrderSolver::calculateAll()
{
    const Solution firstOrder = calculate(factors);
    if(!firstOrder.steps.solved)
    {
        solutions.append(firstOrder);
        return;
    }

    double smallest = Steps::maxAlphaCr;
    for(size_t c = 0; c < factors.size() && !isInterruptionRequested(); c++)
    {
        const Result &r = firstOrder.results.at(c);
        Steps start;
        for(size_t n = 0; n < beams.size(); n++)
        {
            const BeamResult &b = *r.beams.at(n);
            const double l = beam(n).l();
            // the mean value, Simpson is exact for a parabola
            start.axial.push_back(withoutNoise((b.N(0) + 4 * b.N(l / 2) + b.N(l)) / 6, r.pMax));
        }
        solutions.append(calculate({factors.at(c)}, start));
        const double alphaCr = criticalFactor(start.axial, smallest);
        solutions.last().steps.alphaCr = alphaCr;
        smallest = qMin(smallest, alphaCr);
    }
}

// the factor of all loads that makes the structure buckle, infinite above the limit
double SecondOrderSolver::criticalFactor(const std::vector<double> &N, const double &limit) const
{
    const auto isStableWith = [&](const double &factor)
    {
        Steps steps;
        for(const double &axial : N)
            steps.axial.push_back(factor * axial);
        quadmatrix<double> K = make_k(steps);
        K.cutAt(free_n);
        return isPositiveDefinite(K, steps.roundingError);
    };

    double stable = 0, unstable = limit;
    for(size_t n = 0; n < beams.size(); n++)
        if(N[n] < 0)
            unstable = qMin(unstable, SecondOrderBeam::criticalLoad(properties(n)) / -N[n]);
    if(unstable == limit && isStableWith(unstable))
        return INFINITY;

    for(int i = 0; i < 24 && unstable - stable > 1e-5 * unstable; i++) // more digits are not shown
    {
        const double factor = (stable + unstable) / 2;
        (isStableWith(factor) ? stable : unstable) = factor;
    }
    return stable;
}

BeamStiffness SecondOrderSolver::beamStiffness(const int &n, const Steps &steps) const
{
    const double N = steps.normalForce(n);
    if(N == 0)
        return Solver::beamStiffness(n, steps);
    const SecondOrderBeam b(properties(n), N);
    const double l = b.l, EI = b.EI;
    return {properties(n).EA / l, b.factor22 * EI / l / l / l, b.factor23 * EI / l / l, b.factor33 * EI / l, b.factor36 * EI / l};
}

/* A shear hinge moves the end of the beam away from its node, so the normal
 * force causes the moment N * offset. The hinge turns with the node, so a part
 * of the normal force pushes across the beam. */
void SecondOrderSolver::addHinges(const int &n, const Steps &steps, double Ks[12][12]) const
{
    Solver::addHinges(n, steps, Ks);
    const double N = steps.normalForce(n);
    for(int j : {Beam::Ql, Beam::Qr})
    {
        if(!beam(n).joint(j))
            continue;
        double offset[12], rotation[12];
        nodeToBeam(n, j, offset);
        offset[6 + j] = -1;
        nodeToBeam(n, j + 1, rotation);
        const double force = j == Beam::Ql ? N : -N;
        for(int a = 0; a < 12; a++)
            for(int b = 0; b < 12; b++)
                Ks[a][b] += force * (offset[a] * rotation[b] + rotation[a] * offset[b]);
    }
}

std::array<double, 6> SecondOrderSolver::clampedForces(const Load &ld, const Steps &steps) const
{
    const std::array<double, 6> s = Solver::clampedForces(ld, steps);
    const double N = steps.normalForce(ld.at());
    if(N == 0)
        return s;
    const BeamProperties &b = properties(ld.at());
    const double q = ld.isDistributed() ? loadAlongBeam(beam(ld.at()), ld).y() : 0;
    const double kappa = ld.typ() == Load::tempDiffrence ? b.aT * ld.Pz() : 0;
    const double ql = ld.typ() == Load::increasingLinearLoad ? 0 : q, qr = ld.typ() == Load::decreasingLinearLoad ? 0 : q;
    const auto [Q0, M0, Ql, Ml] = SecondOrderBeam(b, N).clampedForces(ql, qr, kappa);
    return {s[0], Q0, M0, s[3], Ql, Ml}; // the forces along the beam stay the same
}

std::shared_ptr<const BeamResult> SecondOrderSolver::beamResult(const int &n, const BeamEnds &ends, const BeamLoad &load, const Steps &steps) const
{
    const double N = steps.normalForce(n);
    if(N == 0)
        return Solver::beamResult(n, ends, load, steps);
    return std::make_shared<SecondOrderResult>(properties(n), N, ends, load);
}
