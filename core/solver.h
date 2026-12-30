// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SOLVER_H
#define SOLVER_H

#include <QThread>
#include <vector>
#include "structure.h"
#include "matrix.h"

// a distributed load in the beam's coordinate system
QPointF loadAlongBeam(const Beam &b, const Load &ld);

// of one combination
struct LoadVector
{
    std::vector<double> p;
    std::vector<double> forcedU; // the displacements of the supports, also behind their springs
};

// all loads of a combination on one beam, in its own coordinate system
struct BeamLoad
{
    double s0[6] = {}; // the forces at the ends if they are clamped
    polynom<1> px{0, 0}, pz{0, 0};
    double dT = 0, dTz = 0;
};

struct Solution
{
    Steps steps;
    QList<Result> results; // empty if it is not solved
};

// the elements of the stiffness matrix of a beam
struct BeamStiffness
{
    double k11, k22, k23, k33, k36;
};

class Solver : public QThread
{
    Q_OBJECT
public:
    explicit Solver(Structure *parent);
    ~Solver();
    void run() override; // calculateAll() and measure the time

    Structure *file() const { return tw; }

signals:
    void calcFinished();
public slots:
    void writeBack();

protected:
    virtual void calculateAll();
    void stop();
    // the combinations are given by the factors of the loads
    Solution calculate(const std::vector<std::vector<double>> &combinations, const Steps &start = {});

    // what is different in second-order theory
    virtual BeamStiffness beamStiffness(const int &n, const Steps &steps) const;
    virtual void addHinges(const int &n, const Steps &steps, double Ks[12][12]) const;     // between the nodes and the ends of the beam
    virtual std::array<double, 6> clampedForces(const Load &ld, const Steps &steps) const; // see Steps::clamped
    virtual std::shared_ptr<const BeamResult> beamResult(const int &n, const BeamEnds &ends, const BeamLoad &load, const Steps &steps) const;

    const inline Node &node(const int &i) const { return nodes[i]; }
    const inline Beam &beam(const int &i) const { return beams[i]; }
    const inline Load &load(const int &i) const { return loads[i]; }
    const BeamProperties &properties(const int &beam) const { return beamProperties[beam]; }

    /* Element helpers, see make_k() for the meaning of the 12 element DOFs. */
    void localStiffness(const int &n, const Steps &steps, double k[6][6]) const;
    void nodeToBeam(const int &n, const int &j, double row[12]) const;
    void elementTransform(const int &n, double A[6][12]) const;
    void elementDofs(const int &n, int dof[12]) const;

    void u_formal();
    quadmatrix<double> make_k(Steps &steps) const;
    void make_loads(Steps &steps) const;
    LoadVector make_p(const Steps &steps, const std::vector<double> &combination) const;
    std::vector<BeamLoad> make_s0(const Steps &steps, const std::vector<double> &combination) const;

    void writeResultsNodes(Result *result, const std::vector<double> &forcedU);
    void writeResultsBeams(Result *r, const Steps &steps, const std::vector<BeamLoad> &beamLoads);

    int f_n;    // the size of K
    int free_n; // DOFs that are not locked, they are the first ones
    std::vector<Dof> dofs;
    std::vector<int> k_index;     // position in K of 3 DOFs for each node
    std::vector<int> joint_index; // and of 6 joints for each beam, -1 if there is none

    Structure *tw;
    std::vector<Node> nodes;
    std::vector<Beam> beams;
    std::vector<BeamProperties> beamProperties; // the library can change while the thread runs
    std::vector<Load> loads;                    // without the factors of the combinations
    std::vector<std::vector<double>> factors;   // load factors of every combination
    QList<Solution> solutions;                  // one for all combinations or one for each

    double duration; // ms
};

#endif // SOLVER_H
