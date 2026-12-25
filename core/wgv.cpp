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

#include "wgv.h"

wgv::wgv(wgv_tw *parent) :
    QThread(parent)
{
    // the thread works on its own copy of the structure

    tw = parent;

    node_n = tw->node_n();
    beam_n = tw->beam_n();

    for(int i = 0; i < tw->node_n(); i++)
        nodes.push_back(tw->node(i));

    for(int i = 0; i < tw->beam_n(); i++)
    {
        beams.push_back(tw->beam(i));
        // the copy already knows its length and angle, so it needs no parent
        beams[i].setParent(0);
    }
    for(const wgv_load &l : tw->loadsAndWeight())
        givenLoads.push_back(l);
    load_n = givenLoads.size();

    // load factors of every combination, see setCombination()
    if(tw->cls_n() == 0)
    {
        // no combinations given: one with all loads
        factors.append(QVector<double>(load_n, 1));
    }
    for(int c = 0; c < tw->cls_n(); c++)
    {
        QVector<double> f(load_n, 0);
        for(int i = 0; i < load_n; i++)
            if(givenLoads[i].set() != -1)
                f[i] = tw->cls(c).facOfBLS(givenLoads[i].set());
        factors.append(f);
    }

    steps.dofs = tw->dofs(&steps.free_n);

    for(wgv *older : tw->findChildren<wgv *>())
        older->requestInterruption();
    tw->calculationThread = this;

    connect(this, SIGNAL(finished()), this, SLOT(writeBack()));

    globalMMax = 0;
    globalPMax = 0;
    globalUMax = 0;

    success = true;
}

wgv::~wgv()
{
    requestInterruption(); // the file can be closed while it is calculated
    wait();
}

void wgv::run()
{
    u_formal(); // number the degrees of freedom
    make_k();   // the stiffness matrix is the same for all combinations
    keepK();
    K.cutAt(f_n - a_n);
    make_loads();

    // one load vector for each combination, solved all at once
    const int comb_n = factors.size();
    std::vector<std::vector<double>> P(comb_n), U;
    for(int c = 0; c < comb_n; c++)
    {
        make_p(c);
        // K_ff * u_f = p_f - K_fs * u_s
        P[c].assign(p.begin(), p.end() - a_n);
        for(int i = 0; i < f_n - a_n; i++)
            for(int j = 0; j < a_n; j++)
                P[c][i] -= K[i][f_n - a_n + j] * ua[j];
    }

    success = solve(K, P, U);
    if(!success)
    {
        // it stopped at a pivot that is 0
        for(int i = 0; i < K.size() && steps.movable < 0; i++)
            if(fabs(K[i][i]) < 1e-05)
                steps.movable = i;
        return;
    }

    for(int c = 0; c < comb_n; c++)
    {
        setCombination(c);
        make_s0();
        make_p(c);
        u = U[c];

        wgv_result r;
        r.u = u;
        r.u.insert(r.u.end(), ua.begin(), ua.end());
        // the locked rows of K are not touched by solve()
        pa.assign(a_n, 0);
        for(int i = 0; i < a_n; i++)
            for(int j = 0; j < f_n; j++)
                pa[i] += K[f_n - a_n + i][j] * r.u[j];
        r.p = p;
        r.r.assign(f_n, 0);
        for(int i = 0; i < a_n; i++)
            r.r[f_n - a_n + i] = pa[i] - p[f_n - a_n + i];

        writeResultsNodes();
        r.beams.resize(beam_n);
        writeResultsBeams(&r);
        storeResults(&r);
    }
}

void wgv::setCombination(const int &c)
{
    // the loads of combination c: every load times its factor
    loads = givenLoads;
    for(int i = 0; i < load_n; i++)
    {
        const double f = factors.at(c).at(i);
        loads[i].setPx(f * givenLoads[i].Px());
        loads[i].setPz(f * givenLoads[i].Pz());
        loads[i].setM(f * givenLoads[i].M());
    }
}

void wgv::storeResults(wgv_result *r)
{
    r->nodes.resize(node_n);
    for(int i = 0; i < node_n; i++)
    {
        wgv_node_result &nr = r->nodes[i];
        nr.u = nodes[i].u();
        nr.w = nodes[i].w();
        nr.phi = nodes[i].phi();
        nr.ax = nodes[i].hasbearing() ? nodes[i].Ax() : 0;
        nr.az = nodes[i].hasbearing() ? nodes[i].Az() : 0;
        nr.am = nodes[i].hasbearing() ? nodes[i].Am() : 0;
    }
    for(int i = 0; i < beam_n; i++)
    {
        wgv_beam_result &br = r->beams[i];
        br.N = beams[i].N();
        br.Q = beams[i].Q();
        br.M = beams[i].M();
        br.u = beams[i].u();
        br.phi = beams[i].phi();
        br.w = beams[i].w();
    }
    results.append(*r);
}

void wgv::writeBack()
{
    if(tw->calculationThread != this) // the structure was changed or there is a newer one
    {
        deleteLater();
        return;
    }
    if(!success)
    {
        tw->steps_ = std::move(steps);
        tw->emitSelectionChanged();
        emit calcFinished();
        deleteLater();
        return;
    }
    tw->results = results;
    tw->steps_ = std::move(steps);
    tw->isCalc = true;
    tw->applyResults();
    tw->globalMMax = globalMMax;
    tw->globalPMax = globalPMax;
    tw->globalUMax = globalUMax;
    tw->emitSelectionChanged();
    emit calcFinished();
    deleteLater();
}

void wgv::writeResultsNodes()
{
    /***************
     *    nodes    *
     ***************/

    double u_, w, phi;
    int i, j, m;

    for(i = 0, j = 0, m = 0; i < node_n; i++)
    {
        if(nodes[i].hasbearing())
        {
            phi = ((nodes[i].bearing().x()) ? ua[m++] : u[j++]);
            w = ((nodes[i].bearing().z()) ? ua[m++] : u[j++]);

            u_ = phi * cos(nodes[i].angle()) - w * sin(nodes[i].angle());
            w = phi * sin(nodes[i].angle()) + w * cos(nodes[i].angle());

            phi = (nodes[i].bearing().phi() ? ua[m++] : u[j++]);
        }
        else
        {
            u_ = u[j++];
            w = u[j++];
            phi = u[j++];
        }

        nodes[i].setU(u_, w, phi);
    }
    for(i = 0, m = 0; i < node_n; i++)
    {
        if(nodes[i].hasbearing())
        {
            if(nodes[i].bearing().x())
            {
                phi = pa[m] - p[f_n - a_n + m];
                m++;
            }
            else if(nodes[i].bearing().xf())
            {
                phi = -(nodes[i].u() * cos(nodes[i].angle()) + nodes[i].w() * sin(nodes[i].angle()) - forcedU[k_index[3 * i]]) * nodes[i].bearing().c_x();
            }
            else
                phi = 0;

            if(nodes[i].bearing().z())
            {
                w = pa[m] - p[f_n - a_n + m];
                m++;
            }
            else if(nodes[i].bearing().zf())
            {
                w = -(nodes[i].w() * cos(nodes[i].angle()) - nodes[i].u() * sin(nodes[i].angle()) - forcedU[k_index[3 * i + 1]]) * nodes[i].bearing().c_z();
            }
            else
            {
                w = 0;
            }

            u_ = phi * cos(nodes[i].angle()) - w * sin(nodes[i].angle());
            w = phi * sin(nodes[i].angle()) + w * cos(nodes[i].angle());

            if(nodes[i].bearing().phi())
            {
                phi = pa[m] - p[f_n - a_n + m];
                m++;
            }
            else if(nodes[i].bearing().phif())
            {
                phi = -(nodes[i].phi() - forcedU[k_index[3 * i + 2]]) * nodes[i].bearing().c_phi();
            }
            else
            {
                phi = 0;
            }

            nodes[i].bearing_editable().setR(u_, w, phi);

            globalPMax = qMax(globalPMax, fabs(nodes[i].bearing().a_x()));
            globalPMax = qMax(globalPMax, fabs(nodes[i].bearing().a_z()));
            globalMMax = qMax(globalMMax, fabs(nodes[i].bearing().a_m()));
        }

        globalUMax = qMax(globalUMax, fabs(nodes[i].u()));
        globalUMax = qMax(globalUMax, fabs(nodes[i].w()));
    }
}

void wgv::writeResultsBeams(wgv_result *r)
{
    /**************
     *   beams    *
     **************/

    for(int n = 0; n < beam_n; n++)
    {
        const wgv_beam_steps &e = steps.beams[n];
        double *v = r->beams[n].v;
        double *s = r->beams[n].s;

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
            r->beams[n].s0[i] = s[i] = s0[6 * n + i];
            for(int j = 0; j < 6; j++)
                s[i] += e.k[i][j] * v[j];
        }

        // section forces at the left end
        const double N0 = -s[0];
        const double Q0 = -s[1];
        const double M0 = -s[2];

        const double u0 = v[0];
        const double w0 = v[1];
        const double p0 = v[2];

        beams[n].N() = px[n] * DiffOp::dx * (-1) + N0;

        beams[n].u() = (beams[n].N() * DiffOp::dx / (beams[n].E() * beams[n].A()) + u0) + polynom<3>(0, 0, dT[n] * beams[n].aT(), 0);

        beams[n].Q() = pz[n] * DiffOp::dx * (-1) + Q0;

        beams[n].M() = beams[n].Q() * DiffOp::dx + M0;

        beams[n].phi() = (beams[n].M() * DiffOp::dx * (-1) / (beams[n].E() * beams[n].I()) - p0) + polynom<4>(0, 0, 0, -dTz[n] * beams[n].aT(), 0);

        beams[n].w() = beams[n].phi() * DiffOp::dx + w0;

        beams[n].N().calcMax();
        beams[n].Q().calcMax();
        beams[n].M().calcMax();

        const double l = beams[n].l();
        globalMMax = qMax(globalMMax, beams[n].M().maxAbs(l));
        globalPMax = qMax(globalPMax, beams[n].N().maxAbs(l));
        globalPMax = qMax(globalPMax, beams[n].Q().maxAbs(l));

        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l() / 4.)));
        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l() / 2.)));
        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l() * 3. / 4.)));
        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l())));
    }
}

void wgv::u_formal()
{
    f_n = steps.dofs.size();  // size of the K-matrix
    a_n = f_n - steps.free_n; // number of locked DOFs, they are at the end

    k_index.resize(3 * node_n);
    joint_index.assign(6 * beam_n, -1);
    for(int i = 0; i < f_n; i++)
    {
        const wgv_dof &d = steps.dofs[i];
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
 * angle of its bearing) and one extra DOF for each joint (index 6+j for the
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

void wgv::localStiffness(const int &n, double k[6][6]) const
{
    const double k11 = beam(n).k11();
    const double k22 = beam(n).k22();
    const double k23 = beam(n).k23();
    const double k33 = beam(n).k33();
    const double k36 = beam(n).k36();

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

void wgv::nodeToBeam(const int &n, const int &j, double row[12]) const
{
    // end displacement j of beam n from the DOFs of the node at that end
    // (left node: element DOFs 0..2, right node: 3..5)
    for(int i = 0; i < 12; i++)
        row[i] = 0;

    const int end = j / 3;
    const double alpha = (end == 0) ? d_alpha_l(n) : d_alpha_r(n);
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

void wgv::elementTransform(const int &n, double A[6][12]) const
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

void wgv::elementDofs(const int &n, int dof[12]) const
{
    for(int i = 0; i < 3; i++)
    {
        dof[i] = k_index[3 * beam(n).leftNodeI() + i];
        dof[3 + i] = k_index[3 * beam(n).rightNodeI() + i];
    }
    for(int j = 0; j < 6; j++)
        dof[6 + j] = joint_index[6 * n + j];
}

void wgv::make_k()
{
    K.setSize(f_n); // init matrix. size calculated in u_formal()
                    // call only after u_formal()!
    steps.beams.resize(beam_n);

    for(int n = 0; n < beam_n; n++)
    {
        auto &[k, A, Ke, Ks, dof] = steps.beams[n];
        localStiffness(n, k);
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

        // springs in the joints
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

        for(int a = 0; a < 12; a++)
        {
            if(dof[a] < 0)
                continue;
            for(int b = 0; b < 12; b++)
            {
                if(dof[b] < 0)
                    continue;
                K[dof[a]][dof[b]] += Ke[a][b] + Ks[a][b];
            }
        }
    }

    // springs in the bearings
    for(int n = 0; n < node_n; n++)
    {
        if(node(n).hasbearing())
        {
            if(node(n).bearing().c_x() != 0)
                K[k_index[3 * n]][k_index[3 * n]] += node(n).bearing().c_x();
            if(node(n).bearing().c_z() != 0)
                K[k_index[3 * n + 1]][k_index[3 * n + 1]] += node(n).bearing().c_z();
            if(node(n).bearing().c_phi() != 0)
                K[k_index[3 * n + 2]][k_index[3 * n + 2]] += node(n).bearing().c_phi();
        }
    }
}

void wgv::keepK()
{
    // solve() overwrites K
    steps.K.resize(f_n);
    for(int i = 0; i < f_n; i++)
    {
        for(int j = 0; j < f_n; j++)
        {
            const double value = withoutNoise(K[i][j], sqrt(K[i][i] * K[j][j])); // no element is bigger
            if(value != 0)
                steps.K[i].insert(j, value);
        }
    }
}

QPointF loadAlongBeam(const wgv_beam &b, const wgv_load &ld)
{
    const std::array<double, 3> q = ld.turned(b.angle());
    return QPointF(q[0], q[1]);
}

void addClampedForces(const wgv_beam &b, const wgv_load &ld, double s[6])
{
    if(ld.isDistributed())
    {
        // N*q*l along the beam, Q*q*l across it, M*q*l^2
        struct
        {
            double Nl, Ql, Ml, Nr, Qr, Mr;
        } f;
        if(ld.typ() == wgv_load::uniformlyDistibutedLoad)
            f = {1. / 2, 1. / 2, 1. / 12, 1. / 2, 1. / 2, 1. / 12};
        else if(ld.typ() == wgv_load::increasingLinearLoad)
            f = {1. / 6, 3. / 20, 1. / 30, 1. / 3, 7. / 20, 1. / 20};
        else
            f = {1. / 3, 7. / 20, 1. / 20, 1. / 6, 3. / 20, 1. / 30};

        const double l = b.l();
        const QPointF q = loadAlongBeam(b, ld);
        s[0] += -q.x() * l * f.Nl;
        s[1] += -q.y() * l * f.Ql;
        s[2] += q.y() * l * l * f.Ml;
        s[3] += -q.x() * l * f.Nr;
        s[4] += -q.y() * l * f.Qr;
        s[5] += -q.y() * l * l * f.Mr;
    }
    else if(ld.typ() == wgv_load::tempChange)
    {
        const double N = b.E() * b.A() * b.aT() * ld.Px();
        s[0] += N;
        s[3] += -N;
    }
    else if(ld.typ() == wgv_load::tempDiffrence)
    {
        const double M = b.E() * b.I() * b.aT() * ld.Pz();
        s[2] += M;
        s[5] += -M;
    }
}

void wgv::make_s0()
{
    // fixed-end forces s0 of every beam in its own coordinate system
    // mapping to the global system in make_p()

    s0.assign(beam_n * 6, 0);

    px.assign(beam_n, polynom<1>(0, 0));
    pz.assign(beam_n, polynom<1>(0, 0));
    dT.assign(beam_n, 0);
    dTz.assign(beam_n, 0);

    for(int n = 0; n < load_n; n++)
    {
        const wgv_load &ld = load(n);
        if(!ld.isOnBeam())
            continue;

        const int b = ld.at();
        const double l = beam(b).l();
        const QPointF q = loadAlongBeam(beam(b), ld);
        addClampedForces(beam(b), ld, &s0[6 * b]);

        if(ld.typ() == wgv_load::uniformlyDistibutedLoad)
        {
            px[b] += polynom<1>(0, q.x());
            pz[b] += polynom<1>(0, q.y());
        }
        else if(ld.typ() == wgv_load::increasingLinearLoad)
        {
            px[b] += polynom<1>(q.x() / l, 0);
            pz[b] += polynom<1>(q.y() / l, 0);
        }
        else if(ld.typ() == wgv_load::decreasingLinearLoad)
        {
            px[b] += polynom<1>(-q.x() / l, q.x());
            pz[b] += polynom<1>(-q.y() / l, q.y());
        }
        else if(ld.typ() == wgv_load::tempChange)
            dT[b] += ld.Px();
        else if(ld.typ() == wgv_load::tempDiffrence)
            dTz[b] += ld.Pz();
        // double loads act on the joints, see make_loads()
    }
}

// the load vector of every load, without the factors of the combinations
void wgv::make_loads()
{
    steps.loads.resize(load_n);
    steps.displacements.resize(load_n);
    for(int n = 0; n < load_n; n++)
    {
        const wgv_load &ld = givenLoads[n];
        QMap<int, double> &rows = steps.loads[n];
        const int at = ld.at();

        if(!ld.isOnBeam())
        {
            // into the node's coordinate system
            const std::array<double, 3> v = ld.turned(node(at).hasbearing() ? node(at).angle() : 0);
            for(int i = 0; i < 3; i++)
            {
                const int row = k_index[3 * at + i];
                if(!ld.isDisplacement())
                {
                    rows[row] = v[i];
                    continue;
                }
                if(v[i] == 0 || !node(at).hasbearing() || !node(at).bearing().holds(i))
                    continue;
                steps.displacements[n][row] = v[i];
                if(!node(at).bearing().fixed(i)) // the other end of the spring moves
                    rows[row] = node(at).bearing().c(i) * v[i];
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
        double s[6] = {};
        addClampedForces(beam(at), ld, s);
        for(int a = 0; a < 12; a++)
        {
            if(dof[a] < 0)
                continue;
            double &row = rows[dof[a]];
            for(int j = 0; j < 6; j++)
                row -= A[j][a] * s[j];
        }
    }
}

void wgv::make_p(const int &c)
{
    p.assign(f_n, 0);
    forcedU.assign(f_n, 0);
    for(int n = 0; n < load_n; n++)
    {
        for(const auto &[row, value] : steps.loads[n].asKeyValueRange())
            p[row] += factors.at(c).at(n) * value;
        for(const auto &[row, value] : steps.displacements[n].asKeyValueRange())
            forcedU[row] += factors.at(c).at(n) * value;
    }
    ua.assign(forcedU.end() - a_n, forcedU.end());
}
