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
};

class wgv_result
{
public:
    QVector<wgv_node_result> nodes;
    QVector<wgv_beam_result> beams;
};

#endif // WGV_RESULTS_H
