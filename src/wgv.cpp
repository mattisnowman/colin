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

#include <QElapsedTimer>
#include "wgv.h"

#include <QTime>

wgv::wgv(wgv_tw *parent) :
    QThread(parent)
{
    // the thread works on its own copy of the structure

    tw = parent;

    nodes = new wgv_node[tw->node_n()];
    beams = new wgv_beam[tw->beam_n()];
    loads = new wgv_load[tw->load_n()];
    givenLoads = new wgv_load[tw->load_n()];

    node_n = tw->node_n();
    beam_n = tw->beam_n();
    load_n = tw->load_n();

    for(int i = 0; i < tw->node_n(); i++)
        nodes[i] = tw->nodes[i];

    for(int i = 0; i < tw->beam_n(); i++)
    {
        beams[i] = tw->beam(i);
        // the copy already knows its length and angle, so it needs no parent
        beams[i].setParent(0);
    }
    for(int i = 0; i < tw->load_n(); i++)
        givenLoads[i] = tw->load(i);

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
            if(givenLoads[i].set() >= 0)
                f[i] = tw->cls(c).facOfBLS(givenLoads[i].set());
        factors.append(f);
    }

    tw->calculationThread = this;

    connect(this, SIGNAL(finished()), this, SLOT(writeBack()));

    globalMMax = 0;
    globalPMax = 0;
    globalUMax = 0;

    dT = 0;
    dTz = 0;
    px = 0;
    pz = 0;
    success = true;
}

wgv::~wgv()
{
    delete[] nodes;
    delete[] beams;
    delete[] loads;
    delete[] givenLoads;
    if(dT)
        delete[] dT;
    if(dTz)
        delete[] dTz;
    if(px)
        delete[] px;
    if(pz)
        delete[] pz;
}

void wgv::run()
{
#ifndef QT_NO_DEBUG
    QElapsedTimer t;
    t.start();
    QTextStream debugS(stdout);
#endif // QT_NO_DEBUG

    u_formal(); // number the degrees of freedom
    make_k();   // the stiffness matrix is the same for all combinations
    K.cutAt(f_n - a_n);

    // one load vector for each combination, solved all at once
    const int comb_n = factors.size();
    quadvector<double> *P = new quadvector<double>[comb_n];
    quadvector<double> *U = new quadvector<double>[comb_n];
    for(int c = 0; c < comb_n; c++)
    {
        setCombination(c);
        make_s0();
        make_p();
        P[c] = p;
    }

#ifndef QT_NO_DEBUG
    debugS << "K" << Qt::endl
           << K << Qt::endl;
    quadmatrix<double> Kcopy(K.fullSize());
    for(int i = 0; i < K.fullSize(); i++)
        for(int j = 0; j < K.fullSize(); j++)
            Kcopy[i][j] = K[i][j];
    Kcopy.cutAt(K.size());
    quadvector<double> *Pcopy = new quadvector<double>[comb_n];
    for(int c = 0; c < comb_n; c++)
        Pcopy[c] = P[c];
#endif

    try
    {
        solve(K, P, U, comb_n);
    }
    catch(SingularMatrixException &e)
    {
        success = false;
        delete[] P;
        delete[] U;
#ifndef QT_NO_DEBUG
        delete[] Pcopy;
#endif
        return;
    }

    // the locked rows of K are not touched by solve()
    submatrix<double> Ka(K, 1, 0);
    ua = quadvector<double>(a_n); // no prescribed displacements (yet)

    for(int c = 0; c < comb_n; c++)
    {
        setCombination(c);
        make_s0();
        p = P[c]; // only the locked part is used, it is unchanged
        u = U[c];
        pa = u * Ka;

#ifndef QT_NO_DEBUG
        debugS << "combination " << c << Qt::endl;
        debugS << "u" << Qt::endl
               << u << Qt::endl;
        debugS << "a" << Qt::endl
               << pa << Qt::endl;
        quadvector<double> pc = u;
        pc *= Kcopy;
        debugS << Qt::endl
               << "p;" << "pc;" << "p-pc;" << Qt::endl;
        for(int i = 0; i < pc.size(); i++)
            debugS << Pcopy[c][i] << ";" << pc[i] << ";" << pc[i] - Pcopy[c][i] << Qt::endl;
#endif

        writeResultsNodes();
        writeResultsBeams();
        storeResults();
    }

    delete[] P;
    delete[] U;

#ifndef QT_NO_DEBUG
    delete[] Pcopy;
    debugS << Qt::endl
           << QString("time elapsed: %1 ms").arg(t.elapsed()) << Qt::endl;
#endif // QT_NO_DEBUG
}

void wgv::setCombination(const int &c)
{
    // the loads of combination c: every load times its factor
    for(int i = 0; i < load_n; i++)
    {
        const double f = factors.at(c).at(i);
        loads[i] = givenLoads[i];
        loads[i].setPx(f * givenLoads[i].Px());
        loads[i].setPz(f * givenLoads[i].Pz());
        loads[i].setM(f * givenLoads[i].M());
    }
}

void wgv::storeResults()
{
    wgv_result r;
    r.nodes.resize(node_n);
    r.beams.resize(beam_n);
    for(int i = 0; i < node_n; i++)
    {
        wgv_node_result &nr = r.nodes[i];
        nr.u = nodes[i].u();
        nr.w = nodes[i].w();
        nr.phi = nodes[i].phi();
        nr.ax = nodes[i].hasbearing() ? nodes[i].Ax() : 0;
        nr.az = nodes[i].hasbearing() ? nodes[i].Az() : 0;
        nr.am = nodes[i].hasbearing() ? nodes[i].Am() : 0;
    }
    for(int i = 0; i < beam_n; i++)
    {
        wgv_beam_result &br = r.beams[i];
        br.N = beams[i].N();
        br.Q = beams[i].Q();
        br.M = beams[i].M();
        br.u = beams[i].u();
        br.phi = beams[i].phi();
        br.w = beams[i].w();
    }
    results.append(r);
}

void wgv::writeBack()
{
    if(tw->calculationThread != this)
    {
        emit calcFinished();
        deleteLater();
        return;
    }
    if(!success)
    {
        emit calcFinished();
        deleteLater();
        return;
    }
    tw->results = results;
    tw->isCalc = true;
    tw->activeCls = qBound(0, tw->activeCls, results.size() - 1);
    tw->applyResults();
    tw->globalMMax = globalMMax;
    tw->globalPMax = globalPMax;
    tw->globalUMax = globalUMax;
    tw->emitSelectionChanged();
    tw->emitCalculationFinished();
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
#ifndef QT_NO_DEBUG

        QTextStream debugg(stdout);

        debugg << "u( " << i << " )" << Qt::endl;
        debugg << u_ << ", " << w << ", " << phi << Qt::endl
               << Qt::endl;

#endif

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
                phi = -(nodes[i].u() * cos(nodes[i].angle()) + nodes[i].w() * sin(nodes[i].angle())) * nodes[i].bearing().c_x();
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
                w = -(nodes[i].w() * cos(nodes[i].angle()) - nodes[i].u() * sin(nodes[i].angle())) * nodes[i].bearing().c_z();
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
                phi = -nodes[i].phi() * nodes[i].bearing().c_phi();
            }
            else
            {
                phi = 0;
            }

            nodes[i].bearing_editable().setR(u_, w, phi);

            globalPMax = qMax(globalUMax, nodes[i].bearing().a_x());
            globalPMax = qMax(globalUMax, nodes[i].bearing().a_z());
            globalMMax = qMax(globalMMax, nodes[i].bearing().a_m());
        }

        globalUMax = qMax(globalUMax, nodes[i].u());
        globalUMax = qMax(globalUMax, nodes[i].w());

#ifndef QT_NO_DEBUG

        QTextStream debugg(stdout);
        if(nodes[i].hasbearing())
        {
            debugg << "R( " << i << " )" << Qt::endl;
            debugg << u_ << ", " << w << ", " << phi << Qt::endl
                   << Qt::endl;
        }
        else
        {
            debugg << "R( " << i << " )" << Qt::endl;
            debugg << 0 << ", " << 0 << ", " << 0 << Qt::endl
                   << Qt::endl;
        }
#endif
    }
}

double wgv::dofValue(const int &formal)
{
    // value of a DOF of the formal u-vector (see u_formal())
    // locked DOFs are at the end of K, their displacement is in ua
    const int i = k_index[formal];
    if(i < f_n - a_n)
        return u[i];
    else
        return ua[i - (f_n - a_n)];
}

void wgv::writeResultsBeams()
{
    /**************
     *   beams    *
     **************/

    for(int n = 0; n < beam_n; n++)
    {
        double k[6][6];
        double A[6][12];
        localStiffness(n, k);
        elementTransform(n, A);

        // element DOFs, see make_k()
        double d[12];
        for(int i = 0; i < 3; i++)
        {
            d[i] = dofValue(3 * beam(n).leftNodeI() + i);
            d[3 + i] = dofValue(3 * beam(n).rightNodeI() + i);
        }
        for(int j = 0; j < 6; j++)
            d[6 + j] = beam(n).joint(j) ? dofValue(u_indexed[6 * n + j]) : 0;

        // end displacements v = A * d
        double v[6];
        for(int j = 0; j < 6; j++)
        {
            v[j] = 0;
            for(int a = 0; a < 12; a++)
                v[j] += A[j][a] * d[a];
        }

        // end forces at the left end s = k * v + s0
        double s[3];
        for(int i = 0; i < 3; i++)
        {
            s[i] = s0[6 * n + i];
            for(int j = 0; j < 6; j++)
                s[i] += k[i][j] * v[j];
        }

#ifndef QT_NO_DEBUG
        QTextStream debugg(stdout);
        debugg << "v( " << n << " ) " << Qt::endl;
        for(int j = 0; j < 6; j++)
            debugg << v[j] << ", ";
        debugg << Qt::endl
               << Qt::endl;
#endif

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

#ifndef QT_NO_DEBUG
        debugg << "px(x)[" << n << "] =" << px[n] << Qt::endl;
        debugg << "N(x)[" << n << "] = " << beams[n]._N << Qt::endl;
        debugg << "u(x)[" << n << "] = " << beams[n]._u << Qt::endl
               << Qt::endl;

        debugg << "pz(x)[" << n << "] =" << pz[n] << Qt::endl;
        debugg << "Q(x)[" << n << "] = " << beams[n]._Q << Qt::endl;
        debugg << "M(x)[" << n << "] = " << beams[n]._M << Qt::endl;
        debugg << "p(x)[" << n << "] = " << beams[n]._p << Qt::endl;
        debugg << "w(x)[" << n << "] = " << beams[n]._w << Qt::endl;

        debugg << Qt::endl
               << Qt::endl;
#endif

        beams[n].N().calcMax();
        beams[n].Q().calcMax();
        beams[n].M().calcMax();

        globalMMax = qMax(globalMMax, fabs(beams[n].M(beams[n].M().max(0))));
        globalMMax = qMax(globalMMax, fabs(beams[n].M(beams[n].M().max(1))));
        globalMMax = qMax(globalMMax, fabs(beams[n].M(0)));
        globalMMax = qMax(globalMMax, fabs(beams[n].M(beams[n].l())));

        globalPMax = qMax(globalPMax, fabs(beams[n].Q(beams[n].Q().max(0))));
        globalPMax = qMax(globalPMax, fabs(beams[n].N(beams[n].N().max(0))));
        globalPMax = qMax(globalPMax, fabs(beams[n].N(0)));
        globalPMax = qMax(globalPMax, fabs(beams[n].N(beams[n].l())));
        globalPMax = qMax(globalPMax, fabs(beams[n].Q(0)));
        globalPMax = qMax(globalPMax, fabs(beams[n].Q(beams[n].l())));

        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l() / 4.)));
        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l() / 2.)));
        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l() * 3. / 4.)));
        globalUMax = qMax(globalUMax, fabs(beams[n].w(beams[n].l())));
    }
}

void wgv::u_formal()
{
    /*
    a_n         ... number of locked DOFs
    f_n         ... size of the K-matrix
    k_index     ... position of every DOF in the K-matrix
    u_indexed   ... number of the additional DOFs from joints
     */

    a_n = 0;          // counted below
    f_n = node_n * 3; // 3 DOFs for each node,
                      // the joints are added below

    for(int i = 0; i < node_n; i++) // count the locked DOFs
    {
        if(nodes[i].hasbearing())
        {
            if(nodes[i].bearing().x())
                a_n++;
            if(nodes[i].bearing().z())
                a_n++;
            if(nodes[i].bearing().phi())
                a_n++;
        }
    }

    u_indexed = quadvector<int>(beam_n * 6);

    for(int j = 0; j < beam_n; j++)
    {
        for(int n = 0; n < 6; n++)
            u_indexed[6 * j + n] = (beam(j).joint(n) ? f_n++ : 0); // number of the additional DOF of the joint, 0 if there is none
    }

    k_index = quadvector<int>(f_n); // element i is the position of DOF #i in the K-matrix

    int j = f_n - a_n; // position of the next locked DOF
    int i;
    int m = 0; // position of the next free DOF
    for(i = 0; i < node_n; i++)
    {
        if(nodes[i].hasbearing())
        {
            k_index[3 * i] = ((nodes[i].bearing().x()) ? j++ : m++);     // first the free DOFs (0 .. f_n-a_n-1),
            k_index[3 * i + 1] = ((nodes[i].bearing().z()) ? j++ : m++); // then the locked DOFs (f_n-a_n .. f_n-1)
            k_index[3 * i + 2] = ((nodes[i].bearing().phi()) ? j++ : m++);
        }
        else
        {
            k_index[3 * i] = m++;
            k_index[3 * i + 1] = m++;
            k_index[3 * i + 2] = m++;
        }
    }
    // the DOFs of the joints are placed between the free and the locked DOFs of the nodes
    for(i *= 3; i < f_n; i++)
    {
        k_index[i] = m++;
    }

#ifndef QT_NO_DEBUG
    QTextStream debugS(stdout);
    debugS << Qt::endl
           << "building formal u-vektor" << Qt::endl;
    debugS << "f_n =" << f_n << Qt::endl;
    debugS << "a_n =" << a_n << Qt::endl;

    debugS << "k_index" << Qt::endl;

    for(int n = 0; n < f_n; n++)
        debugS << "DOF #" << n << " @ " << k_index[n] << Qt::endl;

    debugS << "u_indexed" << Qt::endl;
    for(int n = 0; n < beam_n; n++)
    {
        debugS << "beam " << n << Qt::endl;
        for(int i = 0; i < 6; i++)
        {
            debugS << u_indexed[6 * n + i] << Qt::endl;
        }
    }
#endif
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

void wgv::elementDofs(const int &n, int dof[12])
{
    for(int i = 0; i < 3; i++)
    {
        dof[i] = k_index[3 * beam(n).leftNodeI() + i];
        dof[3 + i] = k_index[3 * beam(n).rightNodeI() + i];
    }
    for(int j = 0; j < 6; j++)
        dof[6 + j] = beam(n).joint(j) ? k_index[u_indexed[6 * n + j]] : -1;
}

void wgv::make_k()
{
    K.setSize(f_n); // init matrix. size calculated in u_formal()
                    // call only after u_formal()!

    for(int n = 0; n < beam_n; n++)
    {
        double k[6][6];
        double A[6][12];
        int dof[12];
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
        double Ke[12][12];
        for(int a = 0; a < 12; a++)
        {
            for(int b = 0; b < 12; b++)
            {
                Ke[a][b] = 0;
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
                    Ke[a][b] += beam(n).spring(j) * B[a] * B[b];
        }

        for(int a = 0; a < 12; a++)
        {
            if(dof[a] < 0)
                continue;
            for(int b = 0; b < 12; b++)
            {
                if(dof[b] < 0)
                    continue;
                K[dof[a]][dof[b]] += Ke[a][b];
            }
        }

#ifndef QT_NO_DEBUG
        QTextStream debugS(stdout);
        debugS << Qt::endl
               << "element KMatrix [ " << n << "]" << Qt::endl;
        for(int a = 0; a < 12; a++)
        {
            for(int b = 0; b < 12; b++)
                debugS << Ke[a][b] << "\t";
            debugS << Qt::endl;
        }
#endif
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

#ifndef QT_NO_DEBUG
    QTextStream debugS(stdout);
    debugS << Qt::endl
           << "global KMatrix" << Qt::endl
           << K << Qt::endl;
#endif
}

void wgv::make_s0()
{
    // fixed-end forces s0 of every beam in its own coordinate system
    // mapping to the global system in make_p()

    s0 = quadvector<double>(beam_n * 6);

    delete[] px;
    delete[] pz;
    delete[] dT;
    delete[] dTz;
    px = new polynom<1>[beam_n];
    pz = new polynom<1>[beam_n];
    dT = new double[beam_n];
    dTz = new double[beam_n];
    for(int i = 0; i < beam_n; i++)
    {
        px[i] = polynom<1>(0, 0);
        pz[i] = polynom<1>(0, 0);
        dT[i] = 0;
        dTz[i] = 0;
    }

    for(int n = 0; n < load_n; n++)
    {
        const wgv_load &ld = load(n);
        if(!ld.isOnBeam())
            continue;

        const int b = ld.at();
        const double l = beam(b).l();
        double *s = &s0[6 * b];

        if(ld.typ() == wgv_load::uniformlyDistibutedLoad ||
           ld.typ() == wgv_load::increasingLinearLoad ||
           ld.typ() == wgv_load::decreasingLinearLoad)
        {
            // the load in the beam's coordinate system
            const double c = cos(beam(b).angle());
            const double sn = sin(beam(b).angle());
            const double qx = c * ld.Px() + sn * ld.Pz();
            const double qz = -sn * ld.Px() + c * ld.Pz();

            // fixed-end forces of a clamped beam: N*q*l along the beam,
            // F*q*l across it, M*q*l^2
            double Nl, Nr, Fl, Ml, Fr, Mr;
            if(ld.typ() == wgv_load::uniformlyDistibutedLoad)
            {
                px[b] += polynom<1>(0, qx);
                pz[b] += polynom<1>(0, qz);
                Nl = 1. / 2;
                Nr = 1. / 2;
                Fl = 1. / 2;
                Ml = 1. / 12;
                Fr = 1. / 2;
                Mr = 1. / 12;
            }
            else if(ld.typ() == wgv_load::increasingLinearLoad)
            {
                px[b] += polynom<1>(qx / l, 0);
                pz[b] += polynom<1>(qz / l, 0);
                Nl = 1. / 6;
                Nr = 1. / 3;
                Fl = 3. / 20;
                Ml = 1. / 30;
                Fr = 7. / 20;
                Mr = 1. / 20;
            }
            else
            {
                px[b] += polynom<1>(-qx / l, qx);
                pz[b] += polynom<1>(-qz / l, qz);
                Nl = 1. / 3;
                Nr = 1. / 6;
                Fl = 7. / 20;
                Ml = 1. / 20;
                Fr = 3. / 20;
                Mr = 1. / 30;
            }

            s[0] += -qx * l * Nl;
            s[1] += -qz * l * Fl;
            s[2] += qz * l * l * Ml;
            s[3] += -qx * l * Nr;
            s[4] += -qz * l * Fr;
            s[5] += -qz * l * l * Mr;
        }
        else if(ld.typ() == wgv_load::tempChange)
        {
            const double N = beam(b).E() * beam(b).A() * beam(b).aT() * ld.Px();
            s[0] += N;
            s[3] += -N;
            dT[b] += ld.Px();
        }
        else if(ld.typ() == wgv_load::tempDiffrence)
        {
            const double M = beam(b).E() * beam(b).I() * beam(b).aT() * ld.Pz();
            s[2] += M;
            s[5] += -M;
            dTz[b] += ld.Pz();
        }
        // double loads act on the joints, see make_p()
    }
}

void wgv::make_p()
{
    p = quadvector<double>(f_n);

    for(int n = 0; n < load_n; n++)
    {
        const wgv_load &ld = load(n);
        const int at = ld.at();

        if(ld.typ() == wgv_load::nodeLoad ||
           ld.typ() == wgv_load::moment)
        {
            // into the node's coordinate system
            const double alpha = node(at).hasbearing() ? node(at).angle() : 0;
            const double c = cos(alpha);
            const double s = sin(alpha);
            p[k_index[3 * at]] += c * ld.Px() + s * ld.Pz();
            p[k_index[3 * at + 1]] += -s * ld.Px() + c * ld.Pz();
            p[k_index[3 * at + 2]] += ld.M();
        }
        else if(ld.typ() == wgv_load::doubleLoadLeft ||
                ld.typ() == wgv_load::doubleLoadRight)
        {
            // a pair of opposite forces in a joint: +P on the node side,
            //-P on the beam side, i.e. P*B with B = R_j - e_(6+j), see make_k().
            // At the right end Px and Pz act the other way round, M does not.
            const bool left = (ld.typ() == wgv_load::doubleLoadLeft);
            const int end = left ? 0 : 3;
            const double P[3] = {left ? ld.Px() : -ld.Px(),
                                 left ? ld.Pz() : -ld.Pz(),
                                 ld.M()};
            int dof[12];
            elementDofs(at, dof);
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
                        p[dof[a]] += P[i] * B[a];
            }
        }
    }

    // equivalent node loads of the fixed-end forces: -A^T * s0
    for(int n = 0; n < beam_n; n++)
    {
        double A[6][12];
        int dof[12];
        elementTransform(n, A);
        elementDofs(n, dof);
        for(int a = 0; a < 12; a++)
        {
            if(dof[a] < 0)
                continue;
            for(int j = 0; j < 6; j++)
                if(A[j][a] != 0)
                    p[dof[a]] -= A[j][a] * s0[6 * n + j];
        }
    }

#ifndef QT_NO_DEBUG
    QTextStream debugS(stdout);
    debugS << "s0 =" << s0 << Qt::endl;
    debugS << "p =" << p << Qt::endl;
    debugS << "p(x)" << Qt::endl;
    for(int i = 0; i < beam_n; i++)
    {
        debugS << "px(x)[" << i << "] = " << px[i] << Qt::endl;
        debugS << "pz(x)[" << i << "] = " << pz[i] << Qt::endl;
    }
    debugS << Qt::endl;
#endif
}
