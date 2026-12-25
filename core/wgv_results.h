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

#ifndef WGV_RESULTS_H
#define WGV_RESULTS_H

#include <cmath>
#include <vector>
#include <QHash>
#include <QMap>
#include <QStringList>
#include <QVector>
#include "polynom.h"

/* results of one load combination, see wgv_tw::setActiveCLS() */

class wgv_node_result
{
public:
    double u, w, phi;  // displacements
    double ax, az, am; // bearing reactions
};

class wgv_beam_result
{
public:
    polynom<2> N;
    polynom<2> Q;
    polynom<3> M;
    polynom<3> u;
    polynom<4> phi;
    polynom<5> w;

    // at both ends in the beam's coordinate system: s = k * v + s0
    double v[6];
    double s0[6];
    double s[6];
};

class wgv_result
{
public:
    QVector<wgv_node_result> nodes;
    QVector<wgv_beam_result> beams;

    // in the order of wgv_steps::dofs: K * u = p + r
    std::vector<double> u;
    std::vector<double> p;
    std::vector<double> r; // reactions, 0 for the free DOFs
};

/* what the solver calculates on the way, the same for all combinations */

// a degree of freedom of a node, or of the end of a beam in the beam's coordinate system
class wgv_dof
{
public:
    int node;      // -1 for the end of a beam
    int beam;      // -1 for a node
    int direction; // u, w, phi. For a beam it is a wgv_beam::position

    bool operator==(const wgv_dof &) const = default;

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

class wgv_beam_steps
{
public:
    double k[6][6];    // stiffness in the beam's coordinate system
    double A[6][12];   // v = A * (DOFs of the beam)
    double Ke[12][12]; // A^T * k * A
    double Ks[12][12]; // the springs of the joints
    int dof[12];       // position in K: left node, right node, joints. -1 if there is no joint
};

class wgv_steps
{
public:
    std::vector<wgv_dof> dofs; // in the order of K, first the free ones
    int free_n = 0;
    int movable = -1;          // the first one without any resistance, there are no results then
    std::vector<wgv_beam_steps> beams;
    std::vector<QHash<int, double>> K; // the rows without their zeros
    std::vector<QMap<int, double>> loads; // the rows of p of every load, in the order of wgv_tw::loadsAndWeight()
    std::vector<QMap<int, double>> displacements; // the same for the forced ones of the supports, also behind their springs
};

// 0 if only a rounding error is left of numbers of this size
inline double withoutNoise(const double &value, const double &size)
{
    return fabs(value) <= 1e-12 * size ? 0 : value;
}

#endif // WGV_RESULTS_H
