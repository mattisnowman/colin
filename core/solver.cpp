// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "solver.h"
#include <QElapsedTimer>

Solver::Solver(Structure *parent) :
    QThread(parent)
{
    // the thread works on its own copy of the structure

    tw = parent;

    for(const Node &n : tw->nodes)
        nodes.push_back(n);
    for(const Beam &original : tw->beams)
    {
        beamProperties.push_back(original);
        Beam &b = beams.emplace_back(original);
        b.l(); // also the angle, it can't calculate them without a parent
        b.setParent(0);
    }
    for(const Load &l : tw->loadsAndWeight())
        loads.push_back(l);

    // load factors of every combination
    if(tw->combination_n() == 0)
    {
        // no combinations given: one with all loads
        factors.push_back(std::vector<double>(loads.size(), 1));
    }
    for(const Combination &c : tw->combinations)
    {
        std::vector<double> f;
        for(const Load &l : loads)
            f.push_back(l.set() == -1 ? 0 : c.facOfLoadSet(l.set()));
        factors.push_back(f);
    }

    u_formal(); // number the degrees of freedom

    for(Solver *older : tw->findChildren<Solver *>())
        older->requestInterruption();
    tw->calculationThread = this;

    connect(this, &Solver::finished, this, &Solver::writeBack);
}

Solver::~Solver()
{
    stop(); // the file can be closed while it is calculated
}

void Solver::stop()
{
    requestInterruption();
    wait();
}

void Solver::run()
{
    QElapsedTimer timer;
    timer.start();
    calculateAll();
    duration = timer.elapsed();
}

void Solver::calculateAll()
{
    solutions.append(calculate(factors));
}

static std::vector<QHash<int, double>> withoutZeros(quadmatrix<double> &K)
{
    std::vector<QHash<int, double>> rows(K.size());
    for(int i = 0; i < K.size(); i++)
    {
        for(int j = 0; j < K.size(); j++)
        {
            const double value = withoutNoise(K[i][j], sqrt(K[i][i] * K[j][j])); // no element of a stable structure is bigger
            if(value != 0)
                rows[i].insert(j, value);
        }
    }
    return rows;
}

Solution Solver::calculate(const std::vector<std::vector<double>> &combinations, const Steps &start)
{
    Solution solution{start, {}};
    auto &[steps, results] = solution;
    steps.dofs = dofs;
    steps.free_n = free_n;
    quadmatrix<double> K = make_k(steps); // the same for all combinations
    steps.K = withoutZeros(K);            // solve() overwrites K
    K.cutAt(free_n);
    make_loads(steps);

    // one load vector for each combination, solved all at once
    std::vector<LoadVector> loadVectors;
    std::vector<std::vector<double>> P, U;
    for(const std::vector<double> &combination : combinations)
    {
        loadVectors.push_back(make_p(steps, combination));
        const auto &[p, forcedU] = loadVectors.back();
        // K_ff * u_f = p_f - K_fs * u_s
        std::vector<double> &pf = P.emplace_back(p.begin(), p.begin() + free_n);
        for(int i = 0; i < free_n; i++)
            for(int j = free_n; j < f_n; j++)
                pf[i] -= K[i][j] * forcedU[j];
    }

    steps.solved = solve(K, P, U, steps.roundingError);
    if(!steps.solved)
    {
        // it stopped at this pivot
        for(int i = 0; i < K.size() && steps.movable < 0; i++)
            if(fabs(K[i][i]) <= steps.roundingError)
                steps.movable = i;
        return solution;
    }

    for(size_t c = 0; c < combinations.size(); c++)
    {
        const auto &[p, forcedU] = loadVectors[c];
        Result r;
        r.u = U[c];
        r.u.insert(r.u.end(), forcedU.begin() + free_n, forcedU.end());
        r.p = p;
        r.r.assign(f_n, 0);
        for(int i = free_n; i < f_n; i++) // solve() does not touch these rows of K
        {
            for(int j = 0; j < f_n; j++)
                r.r[i] += K[i][j] * r.u[j];
            r.r[i] -= p[i];
        }

        writeResultsNodes(&r, forcedU);
        writeResultsBeams(&r, steps, make_s0(steps, combinations.at(c)));
        results.append(r);
    }
    return solution;
}

void Solver::writeBack()
{
    if(tw->calculationThread != this) // the structure was changed or there is a newer one
    {
        deleteLater();
        return;
    }
    tw->calculationTime = duration;
    tw->steps_.clear();
    bool isStable = tw->indeterminacy() >= 0; // a rounding error can hide that it is not
    for(Solution &s : solutions)
    {
        isStable = isStable && s.steps.solved && !s.steps.buckles();
        tw->steps_.append(std::move(s.steps));
    }
    tw->hasSteps_ = true;
    if(isStable)
    {
        tw->results.clear();
        for(const Solution &s : solutions)
            tw->results.append(s.results);
        tw->isCalc = true;
    }
    tw->emitSelectionChanged();
    emit calcFinished();
    deleteLater();
}

void Solver::writeResultsNodes(Result *result, const std::vector<double> &forcedU)
{
    result->nodes.resize(nodes.size());
    for(size_t i = 0; i < nodes.size(); i++)
    {
        const Node &n = nodes[i];
        const Support b = n.hasSupport() ? n.support() : Support();
        const double c = cos(b.angle()), s = sin(b.angle());
        double v[3], r[3]; // in the coordinate system of the support
        for(int d = 0; d < 3; d++)
        {
            const int row = k_index[3 * i + d];
            v[d] = result->u[row];
            r[d] = b.fixed(d) ? result->r[row] : (forcedU[row] - v[d]) * b.c(d); // or of a spring
        }
        NodeResult &nr = result->nodes[i];
        nr = {v[0] * c - v[1] * s, v[0] * s + v[1] * c, v[2],
              r[0] * c - r[1] * s, r[0] * s + r[1] * c, r[2]};
        result->pMax = qMax(result->pMax, qMax(fabs(nr.ax), fabs(nr.az)));
        result->mMax = qMax(result->mMax, fabs(nr.am));
        result->uMax = qMax(result->uMax, qMax(fabs(nr.u), fabs(nr.w)));
    }
}

void Solver::writeResultsBeams(Result *r, const Steps &steps, const std::vector<BeamLoad> &beamLoads)
{
    r->beams.clear();
    for(size_t n = 0; n < beams.size(); n++)
    {
        const BeamSteps &e = steps.beams[n];
        BeamEnds ends;
        double *v = ends.v;
        double *s = ends.s;

        // end displacements v = A * d, d are the element DOFs, see make_k()
        for(int j = 0; j < 6; j++)
        {
            v[j] = 0;
            for(int a = 0; a < 12; a++)
                if(e.dof[a] >= 0)
                    v[j] += e.A[j][a] * r->u[e.dof[a]];
        }

        // end forces s = k * v + s0
        for(int i = 0; i < 6; i++)
        {
            ends.s0[i] = s[i] = beamLoads[n].s0[i];
            for(int j = 0; j < 6; j++)
                s[i] += e.k[i][j] * v[j];
        }

        const std::shared_ptr<const BeamResult> br = beamResult(n, ends, beamLoads[n], steps);
        r->beams.append(br);

        const double l = beams[n].l();
        r->mMax = qMax(r->mMax, br->maxAbs(&BeamResult::M, br->extremesM, l));
        r->pMax = qMax(r->pMax, br->maxAbs(&BeamResult::N, br->extremesN, l));
        r->pMax = qMax(r->pMax, br->maxAbs(&BeamResult::Q, br->extremesQ, l));

        for(const double &x : {l / 4, l / 2, l * 3 / 4, l})
            r->uMax = qMax(r->uMax, fabs(br->w(x)));
    }
}

std::shared_ptr<const BeamResult> Solver::beamResult(const int &n, const BeamEnds &ends, const BeamLoad &load, const Steps &) const
{
    const BeamProperties &b = properties(n);
    const auto br = std::make_shared<FirstOrderResult>(ends);

    // section forces at the left end
    const double N0 = -ends.s[0];
    const double Q0 = -ends.s[1];
    const double M0 = -ends.s[2];

    const double u0 = ends.v[0];
    const double w0 = ends.v[1];
    const double p0 = ends.v[2];

    br->N_ = load.px * DiffOp::dx * (-1) + N0;

    br->u_ = (br->N_ * DiffOp::dx / b.EA + u0) + polynom<3>(0, 0, load.dT * b.aT, 0);

    br->Q_ = load.pz * DiffOp::dx * (-1) + Q0;

    br->M_ = br->Q_ * DiffOp::dx + M0;

    br->phi_ = (br->M_ * DiffOp::dx * (-1) / b.EI - p0) + polynom<4>(0, 0, 0, -load.dTz * b.aT, 0);

    br->w_ = br->phi_ * DiffOp::dx + w0;

    br->N_.calcMax();
    br->Q_.calcMax();
    br->M_.calcMax();
    br->extremesN = {br->N_.max(0)};
    br->extremesQ = {br->Q_.max(0)};
    br->extremesM = {br->M_.max(0), br->M_.max(1)};
    return br;
}

void Solver::u_formal()
{
    dofs = tw->dofs(&free_n);
    f_n = dofs.size();

    k_index.resize(3 * nodes.size());
    joint_index.assign(6 * beams.size(), -1);
    for(int i = 0; i < f_n; i++)
    {
        const Dof &d = dofs[i];
        if(d.beam < 0)
            k_index[3 * d.node + d.direction] = i;
        else
            joint_index[6 * d.beam + d.direction] = i;
    }
}

/*
 * Element stiffness, transformation and assembly
 * ==============================================
 *
 * In its own coordinate system a beam has 6 end displacements
 *
 *     v = [u_l, w_l, phi_l, u_r, w_r, phi_r]
 *
 * and the end forces  s = k * v + s0  with the local stiffness matrix k
 * (see localStiffness()) and the fixed-end forces s0 (see make_s0()).
 *
 * The element has 12 DOFs d: the 3 DOFs of the left node, the 3 DOFs of the
 * right node (both in the node's coordinate system, which is rotated by the
 * angle of its support) and one extra DOF for each joint (index 6+j for the
 * joint at end displacement j). They are connected by  v = A * d,  where row
 * j of A is
 *
 *     - the unit vector of the joint DOF 6+j if the beam has a joint at j,
 *     - the rotation of the node DOFs into the beam's system otherwise
 *       (nodeToBeam()).
 *
 * The element stiffness matrix is then  A^T * k * A  (12x12), the equivalent
 * node loads are  -A^T * s0.  A spring c at joint j connects the node side
 * R_j * d (R_j = nodeToBeam(n, j)) with the joint DOF and adds
 * c * B * B^T  with  B = R_j - e_(6+j).
 *
 * elementDofs() gives the position of the 12 element DOFs in K (-1 for joint
 * DOFs the beam does not have).
 */

BeamStiffness Solver::beamStiffness(const int &n, const Steps &) const
{
    const auto &[l, EA, EI, aT] = properties(n);
    return {EA / l, 12 * EI / (l * l * l), 6 * EI / (l * l), 4 * EI / l, 2 * EI / l};
}

void Solver::localStiffness(const int &n, const Steps &steps, double k[6][6]) const
{
    const auto [k11, k22, k23, k33, k36] = beamStiffness(n, steps);

    const double kl[6][6] = {
        {k11, 0, 0, -k11, 0, 0},
        {0, k22, -k23, 0, -k22, -k23},
        {0, -k23, k33, 0, k23, k36},
        {-k11, 0, 0, k11, 0, 0},
        {0, -k22, k23, 0, k22, k23},
        {0, -k23, k36, 0, k23, k33}};

    for(int i = 0; i < 6; i++)
        for(int j = 0; j < 6; j++)
            k[i][j] = kl[i][j];
}

void Solver::nodeToBeam(const int &n, const int &j, double row[12]) const
{
    // end displacement j of beam n from the DOFs of the node at that end
    // (left node: element DOFs 0..2, right node: 3..5)
    for(int i = 0; i < 12; i++)
        row[i] = 0;

    const int end = j / 3;
    const Node &at = node(end == 0 ? beam(n).leftNodeI() : beam(n).rightNodeI());
    const double alpha = beam(n).angle() - (at.hasSupport() ? at.angle() : 0);
    const double c = cos(alpha);
    const double s = sin(alpha);

    switch(j % 3)
    {
    case 0: // u =  c*U + s*W
        row[3 * end] = c;
        row[3 * end + 1] = s;
        break;
    case 1: // w = -s*U + c*W
        row[3 * end] = -s;
        row[3 * end + 1] = c;
        break;
    case 2: // phi = Phi
        row[3 * end + 2] = 1;
        break;
    }
}

void Solver::elementTransform(const int &n, double A[6][12]) const
{
    for(int j = 0; j < 6; j++)
    {
        if(beam(n).joint(j))
        {
            for(int i = 0; i < 12; i++)
                A[j][i] = 0;
            A[j][6 + j] = 1;
        }
        else
        {
            nodeToBeam(n, j, A[j]);
        }
    }
}

void Solver::elementDofs(const int &n, int dof[12]) const
{
    for(int i = 0; i < 3; i++)
    {
        dof[i] = k_index[3 * beam(n).leftNodeI() + i];
        dof[3 + i] = k_index[3 * beam(n).rightNodeI() + i];
    }
    for(int j = 0; j < 6; j++)
        dof[6 + j] = joint_index[6 * n + j];
}

// springs in the joints
void Solver::addHinges(const int &n, const Steps &, double Ks[12][12]) const
{
    for(int j = 0; j < 6; j++)
    {
        if(!beam(n).joint(j) || beam(n).spring(j) == 0)
            continue;
        double B[12];
        nodeToBeam(n, j, B);
        B[6 + j] = -1;
        for(int a = 0; a < 12; a++)
            for(int b = 0; b < 12; b++)
                Ks[a][b] += beam(n).spring(j) * B[a] * B[b];
    }
}

quadmatrix<double> Solver::make_k(Steps &steps) const
{
    quadmatrix<double> K(f_n);
    steps.beams.resize(beams.size());

    double stiffest = 0;
    for(size_t n = 0; n < beams.size(); n++)
    {
        auto &[k, A, Ke, Ks, dof] = steps.beams[n];
        localStiffness(n, steps, k);
        elementTransform(n, A);
        elementDofs(n, dof);

        // kA = k * A
        double kA[6][12];
        for(int i = 0; i < 6; i++)
        {
            for(int b = 0; b < 12; b++)
            {
                kA[i][b] = 0;
                for(int j = 0; j < 6; j++)
                    kA[i][b] += k[i][j] * A[j][b];
            }
        }

        // Ke = A^T * k * A
        for(int a = 0; a < 12; a++)
        {
            for(int b = 0; b < 12; b++)
            {
                Ke[a][b] = Ks[a][b] = 0;
                for(int i = 0; i < 6; i++)
                    Ke[a][b] += A[i][a] * kA[i][b];
            }
        }

        addHinges(n, steps, Ks);

        for(int a = 0; a < 12; a++)
        {
            if(dof[a] < 0)
                continue;
            stiffest = qMax(stiffest, Ke[a][a] + Ks[a][a]);
            for(int b = 0; b < 12; b++)
            {
                if(dof[b] < 0)
                    continue;
                K[dof[a]][dof[b]] += Ke[a][b] + Ks[a][b];
            }
        }
    }

    // that of a single element is 1e-16, they add up in large structures
    steps.roundingError = 1e-13 * stiffest;

    // springs in the supports
    for(size_t n = 0; n < nodes.size(); n++)
        for(int i = 0; i < 3 && node(n).hasSupport(); i++)
            K[k_index[3 * n + i]][k_index[3 * n + i]] += node(n).support().c(i);
    return K;
}

QPointF loadAlongBeam(const Beam &b, const Load &ld)
{
    const std::array<double, 3> q = ld.turned(b.angle());
    return QPointF(q[0], q[1]);
}

std::array<double, 6> Solver::clampedForces(const Load &ld, const Steps &) const
{
    const auto &[l, EA, EI, aT] = properties(ld.at());
    if(ld.isDistributed())
    {
        // N*q*l along the beam, Q*q*l across it, M*q*l^2
        struct
        {
            double Nl, Ql, Ml, Nr, Qr, Mr;
        } f;
        if(ld.typ() == Load::uniformlyDistibutedLoad)
            f = {1. / 2, 1. / 2, 1. / 12, 1. / 2, 1. / 2, 1. / 12};
        else if(ld.typ() == Load::increasingLinearLoad)
            f = {1. / 6, 3. / 20, 1. / 30, 1. / 3, 7. / 20, 1. / 20};
        else
            f = {1. / 3, 7. / 20, 1. / 20, 1. / 6, 3. / 20, 1. / 30};

        const QPointF q = loadAlongBeam(beam(ld.at()), ld);
        return {-q.x() * l * f.Nl, -q.y() * l * f.Ql, q.y() * l * l * f.Ml,
                -q.x() * l * f.Nr, -q.y() * l * f.Qr, -q.y() * l * l * f.Mr};
    }
    if(ld.typ() == Load::tempChange)
    {
        const double N = EA * aT * ld.Px();
        return {N, 0, 0, -N, 0, 0};
    }
    const double M = EI * aT * ld.Pz(); // of a temperature difference
    return {0, 0, M, 0, 0, -M};
}

std::vector<BeamLoad> Solver::make_s0(const Steps &steps, const std::vector<double> &combination) const
{
    std::vector<BeamLoad> beamLoads(beams.size());
    for(size_t n = 0; n < loads.size(); n++)
    {
        Load ld = load(n);
        if(!ld.isOnBeam())
            continue;
        ld.setPx(combination.at(n) * ld.Px());
        ld.setPz(combination.at(n) * ld.Pz());

        const int b = ld.at();
        auto &[s0, px, pz, dT, dTz] = beamLoads[b];
        const double l = beam(b).l();
        const QPointF q = loadAlongBeam(beam(b), ld);
        for(int i = 0; i < 6; i++)
            s0[i] += combination.at(n) * steps.clamped[n][i];

        if(ld.typ() == Load::uniformlyDistibutedLoad)
        {
            px += polynom<1>(0, q.x());
            pz += polynom<1>(0, q.y());
        }
        else if(ld.typ() == Load::increasingLinearLoad)
        {
            px += polynom<1>(q.x() / l, 0);
            pz += polynom<1>(q.y() / l, 0);
        }
        else if(ld.typ() == Load::decreasingLinearLoad)
        {
            px += polynom<1>(-q.x() / l, q.x());
            pz += polynom<1>(-q.y() / l, q.y());
        }
        else if(ld.typ() == Load::tempChange)
            dT += ld.Px();
        else if(ld.typ() == Load::tempDiffrence)
            dTz += ld.Pz();
        // double loads act on the joints, see make_loads()
    }
    return beamLoads;
}

// the load vector of every load, without the factors of the combinations
void Solver::make_loads(Steps &steps) const
{
    for(const Load &ld : loads)
    {
        QMap<int, double> &rows = steps.loads.emplace_back();
        QMap<int, double> &displacements = steps.displacements.emplace_back();
        std::array<double, 6> &s0 = steps.clamped.emplace_back();
        const int at = ld.at();

        if(!ld.isOnBeam())
        {
            // into the node's coordinate system
            const std::array<double, 3> v = ld.turned(node(at).hasSupport() ? node(at).angle() : 0);
            for(int i = 0; i < 3; i++)
            {
                const int row = k_index[3 * at + i];
                if(!ld.isDisplacement())
                {
                    rows[row] = v[i];
                    continue;
                }
                if(v[i] == 0 || !node(at).hasSupport() || !node(at).support().holds(i))
                    continue;
                displacements[row] = v[i];
                if(!node(at).support().fixed(i)) // the other end of the spring moves
                    rows[row] = node(at).support().c(i) * v[i];
            }
            continue;
        }

        const auto &A = steps.beams[at].A;
        const int *dof = steps.beams[at].dof;
        if(ld.isDouble())
        {
            // a pair of opposite forces in a joint: +P on the node side,
            //-P on the beam side, i.e. P*B with B = R_j - e_(6+j), see make_k().
            // At the right end Px and Pz act the other way round, M does not.
            const bool left = ld.isLeft();
            const int end = left ? 0 : 3;
            const double P[3] = {left ? ld.Px() : -ld.Px(),
                                 left ? ld.Pz() : -ld.Pz(),
                                 ld.M()};
            for(int i = 0; i < 3; i++)
            {
                const int j = end + i;
                if(!beam(at).joint(j) || P[i] == 0)
                    continue;
                double B[12];
                nodeToBeam(at, j, B);
                B[6 + j] = -1;
                for(int a = 0; a < 12; a++)
                    if(dof[a] >= 0 && B[a] != 0)
                        rows[dof[a]] += P[i] * B[a];
            }
            continue;
        }

        // equivalent node loads of the fixed-end forces: -A^T * s0
        s0 = clampedForces(ld, steps);
        for(int a = 0; a < 12; a++)
        {
            if(dof[a] < 0)
                continue;
            double &row = rows[dof[a]];
            for(int j = 0; j < 6; j++)
                row -= A[j][a] * s0[j];
        }
    }
}

LoadVector Solver::make_p(const Steps &steps, const std::vector<double> &combination) const
{
    LoadVector load{std::vector<double>(f_n), std::vector<double>(f_n)};
    for(size_t n = 0; n < loads.size(); n++)
    {
        for(const auto &[row, value] : steps.loads[n].asKeyValueRange())
            load.p[row] += combination.at(n) * value;
        for(const auto &[row, value] : steps.displacements[n].asKeyValueRange())
            load.forcedU[row] += combination.at(n) * value;
    }
    return load;
}
