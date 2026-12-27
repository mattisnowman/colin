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

#include "beam.h"
#include "structure.h"

Beam::Beam(Structure *parent)
{
    par = parent;
    for(int i = 0; i < 6; i++)
    {
        gel[i] = 0;
        spr[i] = 0;
    }
    mt = 0;
    qs = 0;
    dirty = true;
}

Beam::Beam(Structure *parent, int leftN, int rightN, int material, int qS)
{
    par = parent;
    for(int i = 0; i < 6; i++)
    {
        gel[i] = 0;
        spr[i] = 0;
    }
    node_l = leftN;
    node_r = rightN;
    mt = material;
    qs = qS;
    dirty = true;
}

Beam::Beam(const Beam &other) :
    Element()
{
    *this = other;
}

Beam &Beam::operator=(const Beam &other)
{
    par = other.par;
    for(int i = 0; i < 6; i++)
    {
        gel[i] = other.joint(i);
        spr[i] = other.spring(i);
    }
    node_l = other.leftNodeI();
    node_r = other.rightNodeI();
    mt = other.mt;
    qs = other.qs;
    len = other.l();
    alp = other.angle();
    dirty = false;
    return *this;
}

QTransform Beam::transform() const
{
    QTransform t;
    t.translate(leftNode().x(), leftNode().z());
    t.rotate(angle() * 180 / M_PI);
    return t;
}

const Node &Beam::leftNode() const
{
    return (par->node(node_l));
}

const Node &Beam::rightNode() const
{
    return (par->node(node_r));
}

void Beam::calcLen() const
{
    if(leftNode().x() < rightNode().x())
        alp = atan((leftNode().z() - rightNode().z()) / (leftNode().x() - rightNode().x()));
    else
        alp = atan((leftNode().z() - rightNode().z()) / (leftNode().x() - rightNode().x())) + M_PI;
    if(alp >= M_PI)
        alp = alp - 2 * M_PI;

    len = sqrt((leftNode().x() - rightNode().x()) * (leftNode().x() - rightNode().x()) +
               (leftNode().z() - rightNode().z()) * (leftNode().z() - rightNode().z()));
    dirty = false;
}

const double &Beam::angle() const
{
    if(dirty)
        calcLen();

    return (alp);
}

const double &Beam::l() const
{
    if(dirty)
        calcLen();
    return len;
}

void Beam::setJoint(const int &pos, const bool &thereIsAJoint)
{
    gel[pos] = thereIsAJoint;
    if(!thereIsAJoint)
        spr[pos] = 0;
}

void Beam::setSpring(const int &pos, const double &c_f)
{
    spr[pos] = c_f;
    gel[pos] = true;
}
