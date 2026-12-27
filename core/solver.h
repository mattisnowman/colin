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

#ifndef SOLVER_H
#define SOLVER_H

#include <QThread>
#include <vector>
#include "structure.h"
#include "matrix.h"

// a distributed load in the beam's coordinate system
QPointF loadAlongBeam(const Beam &b, const Load &ld);
// adds the forces at both ends of the clamped beam: N, Q and M
void addClampedForces(const Beam &b, const Load &ld, double s[6]);

class Solver : public QThread
{
    Q_OBJECT
public:
    explicit Solver(Structure *parent);
    ~Solver();
    void run();

    Structure *file() const { return tw; }

signals:
    void calcFinished();
public slots:
    void writeBack();

private:
    const inline Node &node(const int &i) const { return nodes[i]; }
    const inline Beam &beam(const int &i) const { return beams[i]; }
    const inline Load &load(const int &i) const { return loads[i]; }
    const inline Node &leftN(const Beam &b) const { return nodes[b.leftNodeI()]; }
    const inline Node &rightN(const Beam &b) const { return nodes[b.rightNodeI()]; }

    double d_alpha_l(const int &n) const
    {
        if(node(beam(n).leftNodeI()).hasSupport())
            return beam(n).angle() - node(beam(n).leftNodeI()).angle();
        else
            return beam(n).angle();
    }

    double d_alpha_r(const int &n) const
    {
        if(node(beam(n).rightNodeI()).hasSupport())
            return beam(n).angle() - node(beam(n).rightNodeI()).angle();
        else
            return beam(n).angle();
    }

    /* Element helpers, see make_k() for the meaning of the 12 element DOFs. */
    void localStiffness(const int &n, double k[6][6]) const;
    void nodeToBeam(const int &n, const int &j, double row[12]) const;
    void elementTransform(const int &n, double A[6][12]) const;
    void elementDofs(const int &n, int dof[12]) const;

    void u_formal();
    void make_k();
    void keepK();

    void make_loads();
    void make_p(const int &c);
    void make_s0();

    void writeResultsNodes();
    void writeResultsBeams(Result *r);

    void setCombination(const int &c);
    void storeResults(Result *r);

    int f_n;
    int a_n;

    std::vector<double> s0;
    std::vector<double> p;
    std::vector<double> u;
    std::vector<double> ua;
    std::vector<double> forcedU; // the displacements of the supports, also behind their springs
    std::vector<double> pa;

    std::vector<int> k_index;     // position in K of 3 DOFs for each node
    std::vector<int> joint_index; // and of 6 joints for each beam, -1 if there is none

    quadmatrix<double> K;
    double roundingError; // of the elements of K

    Structure *tw;
    std::vector<Node> nodes;
    std::vector<Beam> beams;
    std::vector<Load> loads;        // the loads of the current combination
    std::vector<Load> givenLoads;   // the loads as given by the user
    QList<QVector<double>> factors; // load factors of every combination
    QList<Result> results;          // results of every combination
    Steps steps;
    std::vector<polynom<1>> px;
    std::vector<polynom<1>> pz;
    std::vector<double> dT;
    std::vector<double> dTz;

    double globalMMax;
    double globalPMax;
    double globalUMax;

    int node_n;
    int beam_n;
    int load_n;

    bool success;
};

#endif // SOLVER_H
