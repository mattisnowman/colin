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

#include "wgv_tw.h"

wgv_tw::wgv_tw() :
    QObject()
{
    isCalc = false;
    currentBls = -1;

    lOBeam = -1;
    lONode = -1;
    lOLoad = -1;

    // a force of 50 kN is 1 m long
    scale_m = 1. / 50e3;
    scale_p = 1. / 50e3;
    scale_lineLoad = 1. / 50e3;
    scale_u = 100;
    scale_results = 1;

    calculationThread = 0;

    connect(&LIB, SIGNAL(matEdited(int)),
                         this, SLOT(resetCals()));

    connect(&LIB, SIGNAL(profileEdited(int)),
                         this, SLOT(resetCals()));
}

bool wgv_tw::isCalculated() const
{
    return isCalc;
}

// the object that is drawn or moved keeps its number when another one is removed or inserted
static void followRemove(int *last, const int &removed)
{
    if(*last == removed)
        *last = -1;
    else if(*last > removed)
        (*last)--;
}

static void followInsert(int *last, const int &inserted)
{
    if(*last >= inserted)
        (*last)++;
}

void wgv_tw::commandEdit(const int &k, const wgv_node &n)
{
    resetCals();
    nodes[k] = n;
    for(int i = 0; i < beams.size(); i++)
    {
        if(beam(i).leftNodeI() == k || beam(i).rightNodeI() == k)
            beam(i).setDirty();
    }
    emit changedNode(k);
}

void wgv_tw::commandRemove(const int &k, const wgv_node &)
{
    resetCals();
    for(int i = 0; i < load_n();)
    {
        if(!load(i).isOnBeam())
        {
            if(load(i).at() == k)
            {
                emit removed(i, load(i));
                continue;
            }
            else if(load(i).at() > k)
            {
                loads[i].setBeam(load(i).at() - 1);
            }
        }
        i++;
    }
    for(int i = 0; i < beam_n();)
    {
        if(beam(i).leftNodeI() == k ||
           beam(i).rightNodeI() == k)
        {
            emit removed(i, beam(i));
            continue;
        }
        beams[i].setLeftNode(beam(i).leftNodeI() - ((beam(i).leftNodeI() > k) ? 1 : 0));
        beams[i].setRightNode(beam(i).rightNodeI() - ((beam(i).rightNodeI() > k) ? 1 : 0));
        i++;
    }
    nodes.removeAt(k);
    followRemove(&lONode, k);
    emit erasedNode(k);
}

void wgv_tw::commandInsert(const int &o, const wgv_node &n)
{
    resetCals();
    nodes.insert(o, n);
    followInsert(&lONode, o);
    if(o != node_n() - 1)
    {
        for(int i = beam_n() - 1; i >= 0; i--)
        {
            if(!(beam(i).leftNodeI() < o))
                beams[i].setLeftNode(beam(i).leftNodeI() + 1);
            if(!(beam(i).rightNodeI() < o))
                beams[i].setRightNode(beam(i).rightNodeI() + 1);
        }
        for(int i = load_n() - 1; i >= 0; i--)
        {
            if(!load(i).isOnBeam() && load(i).at() >= o)
                loads[i].setBeam(load(i).at() + 1);
        }
    }
    emit addedNode(o);
}

void wgv_tw::commandEdit(const int &o, const wgv_beam &n)
{
    resetCals();
    beams[o] = n;
    emit changedBeam(o);
}

void wgv_tw::commandRemove(const int &o, const wgv_beam &)
{
    resetCals();
    for(int i = 0; i < load_n();)
    {
        if(load(i).isOnBeam())
        {
            if(load(i).at() == o)
            {
                emit removed(i, load(i));
                continue;
            }
            else if(load(i).at() > o)
            {
                loads[i].setBeam(load(i).at() - 1);
            }
        }
        i++;
    }

    beams.removeAt(o);
    followRemove(&lOBeam, o);
    emit erasedBeam(o);
}

void wgv_tw::commandInsert(const int &o, const wgv_beam &n)
{
    resetCals();
    for(int i = 0; i < load_n();)
    {
        if(load(i).isOnBeam())
        {
            if(!(load(i).at() < o))
            {
                loads[i].setBeam(load(i).at() + 1);
            }
        }
        i++;
    }
    beams.insert(o, n);
    followInsert(&lOBeam, o);
    emit addedBeam(o);
}

void wgv_tw::commandEdit(const int &o, const wgv_load &n)
{
    resetCals();
    loads[o] = n;
    emit changedLoad(o);
}

void wgv_tw::commandRemove(const int &o, const wgv_load &)
{
    resetCals();
    loads.removeAt(o);
    followRemove(&lOLoad, o);
    emit erasedLoad(o);
}

void wgv_tw::commandInsert(const int &o, const wgv_load &n)
{
    resetCals();
    loads.insert(o, n);
    followInsert(&lOLoad, o);
    emit addedLoad(o);
}

void wgv_tw::commandEdit(const int &o, const wgv_bls &n)
{
    // only name and color, the results stay valid
    basicloadsets[o] = n;
    emit changedBLS(o);
}

void wgv_tw::commandRemove(const int &o, const wgv_bls &)
{
    // the loads of this set lose it, the combinations drop it (undoable)
    for(int i = 0; i < load_n(); i++)
    {
        if(load(i).set() == o)
        {
            wgv_load l(load(i));
            l.setSet(-1);
            emit edited(i, l);
        }
    }
    for(int i = 0; i < cls_n(); i++)
    {
        if(cls(i).contains(o))
        {
            wgv_cls c(cls(i));
            for(int j = c.count() - 1; j >= 0; j--)
                if(c.bls(j) == o)
                    c.removeBLS(j);
            emit edited(i, c);
        }
    }

    // the following sets move down
    // (all of it before any signal, the indices have to fit to the list)
    basicloadsets.removeAt(o);
    for(int i = 0; i < load_n(); i++)
        if(load(i).set() > o)
            loads[i].setSet(load(i).set() - 1);
    for(int i = 0; i < cls_n(); i++)
        for(int j = 0; j < cls(i).count(); j++)
            if(cls(i).bls(j) > o)
                combinedloadsets[i].setBLS(j, cls(i).bls(j) - 1);
    if(currentBls > o || currentBls >= bls_n())
        currentBls--; //-1 after the last one
    emit erasedBLS(o);
}

void wgv_tw::commandInsert(const int &o, const wgv_bls &n)
{
    basicloadsets.insert(o, n);

    // the following sets move up
    for(int i = 0; i < load_n(); i++)
        if(!(load(i).set() < o))
            loads[i].setSet(load(i).set() + 1);
    for(int i = 0; i < cls_n(); i++)
        for(int j = 0; j < cls(i).count(); j++)
            if(!(cls(i).bls(j) < o))
                combinedloadsets[i].setBLS(j, cls(i).bls(j) + 1);
    if(currentBls >= o || currentBls == -1)
        currentBls++; // 0 for the first one
    emit addedBLS(o);
}

void wgv_tw::commandEdit(const int &o, const wgv_cls &n)
{
    bool sameCombination = (cls(o).count() == n.count());
    for(int j = 0; sameCombination && j < n.count(); j++)
        sameCombination = (cls(o).bls(j) == n.bls(j) && cls(o).fac(j) == n.fac(j));
    if(!sameCombination)
    {
        resetCals();
    }
    combinedloadsets[o] = n;
    emit changedCLS(o);
}

void wgv_tw::commandRemove(const int &o, const wgv_cls &)
{
    resetCals();
    combinedloadsets.removeAt(o);
    if(activeCls.takeAt(o) && !activeCls.contains(true) && cls_n() > 0)
        activeCls[qMin(o, cls_n() - 1)] = true; // show its neighbour instead
    emit erasedCLS(o);
}

void wgv_tw::commandInsert(const int &o, const wgv_cls &n)
{
    resetCals();
    combinedloadsets.insert(o, n);
    activeCls.insert(o, cls_n() == 1); // the first one is shown at once
    emit addedCLS(o);
}

int wgv_tw::addNode(const wgv_node &n)
{
    isCalc = false;
    calculationThread = 0;
    emit appended(n);
    return node_n() - 1;
}

void wgv_tw::editNode(const int &k, const wgv_node &n)
{
    Q_ASSERT(!(k < 0 || k >= node_n()));
    emit edited(k, n);
}

void wgv_tw::setBearing(const int &k, const wgv_bearing &b)
{
    Q_ASSERT(!(k < 0 || k >= node_n()));
    wgv_node after = nodes[k];
    if(b.form() == wgv_bearing::NoBear)
        after.removeBearing();
    else
        after.setBearing(b);
    beginScript(tr("edit node %1").arg(k));
    emit edited(k, after);
    for(int i = load_n() - 1; i >= 0; i--)
    {
        const wgv_load l = load(i);
        if(!l.isDisplacement() || l.at() != k)
            continue;
        std::array<double, 3> d = l.turned(b.angle());
        bool changed = false;
        for(int j = 0; j < 3; j++)
        {
            if(qFuzzyIsNull(d[j]) || b.holds(j))
                continue;
            d[j] = 0;
            changed = true;
        }
        if(!changed)
            continue;
        d = wgv_load(l.typ(), k, d[0], d[1], d[2]).turned(-b.angle());
        if(qFuzzyIsNull(d[0]) && qFuzzyIsNull(d[1]) && qFuzzyIsNull(d[2]))
            removeLoad(i);
        else
            editLoad(i, wgv_load(l.typ(), k, d[0], d[1], d[2], l.set()));
    }
    endScript();
}

void wgv_tw::removeNode(const int &o)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    emit beginS(tr("remove node %1").arg(o));
    emit removed(o, nodes.at(o));
    emit endS();
}

void wgv_tw::setX(const int &o, const double &xn)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    wgv_node n(node(o));
    n.setX(xn);
    emit edited(o, n);
}

void wgv_tw::setZ(const int &o, const double &zn)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    wgv_node n(node(o));
    n.setZ(zn);
    emit edited(o, n);
}

void wgv_tw::setAngle(const int &o, const double &alphan)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    wgv_node n(nodes[o]);
    n.bearing_editable().setAngle(alphan);
    emit edited(o, n);
}

void wgv_tw::moveNode(const int &o, const QPointF &p)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    wgv_node after = nodes[o];
    after.setX(p.x());
    after.setZ(p.y());
    emit edited(o, after);
}

int wgv_tw::addBeam(const wgv_beam &n)
{
    if(n.leftNodeI() == n.rightNodeI())
        return -1;
    emit appended(n);
    return beam_n() - 1;
}

void wgv_tw::editBeam(const int &o, const wgv_beam &n)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    emit edited(o, n);
}

void wgv_tw::removeBeam(const int &o)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    emit beginS(tr("remove beam %1").arg(o));
    emit removed(o, beams.at(o));
    emit endS();
}

void wgv_tw::setLeft(const int &o, const int &Ln)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    Q_ASSERT(!(Ln < 0 || Ln >= node_n()));
    wgv_beam b(beam(o));
    b.setLeftNode(Ln);
    emit edited(o, b);
}

void wgv_tw::setRight(const int &o, const int &Rn)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    Q_ASSERT(!(Rn < 0 || Rn >= node_n()));
    wgv_beam b(beam(o));
    b.setRightNode(Rn);
    emit edited(o, b);
}

void wgv_tw::setJoint(const int &beamnr, const int &pos, const bool &thereIsAJoint)
{
    Q_ASSERT(!(beamnr < 0 || beamnr >= beam_n()));
    wgv_beam b(beams[beamnr]);
    b.setJoint(pos, thereIsAJoint);
    emit edited(beamnr, b);
}

void wgv_tw::setSpring(const int &beamnr, const int &pos, const double &c_f)
{
    Q_ASSERT(!(beamnr < 0 || beamnr >= beam_n()));
    wgv_beam b(beams[beamnr]);
    b.setSpring(pos, c_f);
    emit edited(beamnr, b);
}

void wgv_tw::setMat(const int &o, const int &matIndex)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    wgv_beam b(beams[o]);
    b.setMat(matIndex);
    emit edited(o, b);
}

void wgv_tw::setProfile(const int &o, const int &QsIndex)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    wgv_beam b(beams[o]);
    b.setQs(QsIndex);
    emit edited(o, b);
}

void wgv_tw::setMat(const int &o, const QString &matName)
{
    setMat(o, LIB.IndexFromMatByName(matName));
}

void wgv_tw::setProfile(const int &o, const QString &QsName)
{
    setProfile(o, LIB.IndexFromProfileByName(QsName));
}

// All these beams get the same new node at p, its number is returned. The old
// beam is the left part, the right one is new. The hinges stay at the outer ends
// and the loads where they are.
int wgv_tw::splitBeams(const QList<int> &which, const QPointF &p)
{
    beginScript(tr("insert node into beam"));
    const int newNode = addNode(wgv_node(p.x(), p.y()));
    for(const int &i : which)
    {
        const double at = QLineF(beam(i).leftNode().toQPointF(), p).length() / beam(i).l();
        wgv_beam left(beam(i)), right(beam(i));
        left.setRightNode(newNode);
        right.setLeftNode(newNode);
        for(int j = 0; j < 3; j++)
        {
            left.setJoint(wgv_beam::Nr + j, false);
            right.setJoint(wgv_beam::Nl + j, false);
        }
        editBeam(i, left);
        splitLoads(i, addBeam(right), at);
    }
    endScript();
    return newNode;
}

static wgv_load partOfLoad(wgv_load l, const int &beam, const wgv_load::form &typ, const double &factor)
{
    l.setBeam(beam);
    l.setTyp(typ);
    l.setP(QPointF(l.Px(), l.Pz()) * factor);
    return l;
}

// The loads of the beam left, that was split at (0 to 1) of its old length.
// A triangle is a triangle on one part and a trapezoid on the other one.
void wgv_tw::splitLoads(const int &left, const int &right, const double &at)
{
    const int n = load_n(); // the new loads are behind the old ones
    for(int i = 0; i < n; i++)
    {
        const wgv_load l(load(i));
        if(!l.isOnBeam() || l.at() != left)
            continue;
        switch(l.typ())
        {
        case wgv_load::doubleLoadLeft:
        case wgv_load::doubleMomentLeft:
            break;
        case wgv_load::doubleLoadRight:
        case wgv_load::doubleMomentRight:
            setPos(i, right);
            break;
        case wgv_load::increasingLinearLoad:
            editLoad(i, partOfLoad(l, left, l.typ(), at));
            addLoad(partOfLoad(l, right, wgv_load::uniformlyDistibutedLoad, at));
            addLoad(partOfLoad(l, right, l.typ(), 1 - at));
            break;
        case wgv_load::decreasingLinearLoad:
            editLoad(i, partOfLoad(l, left, wgv_load::uniformlyDistibutedLoad, 1 - at));
            addLoad(partOfLoad(l, left, l.typ(), at));
            addLoad(partOfLoad(l, right, l.typ(), 1 - at));
            break;
        default: // uniform loads and temperatures
            addLoad(partOfLoad(l, right, l.typ(), 1));
        }
    }
}

int wgv_tw::addLoad(const wgv_load &n)
{
    emit appended(n);
    return load_n() - 1;
}

void wgv_tw::editLoad(const int &o, const wgv_load &n)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    emit edited(o, n);
}

void wgv_tw::removeLoad(const int &o)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    emit removed(o, loads.at(o));
}

void wgv_tw::prepareFor(const wgv_load &l)
{
    if(l.isDisplacement())
    {
        wgv_node n(node(l.at()));
        wgv_bearing b = n.hasbearing() ? n.bearing() : wgv_bearing();
        const std::array<double, 3> d = l.turned(b.angle());
        bool changed = false;
        for(int i = 0; i < 3; i++)
        {
            if(qFuzzyIsNull(d[i]) || b.holds(i))
                continue;
            b.setFixed(i, true);
            changed = true;
        }
        if(changed)
            setBearing(l.at(), b);
        return;
    }
    if(!l.isDouble())
        return;
    wgv_beam b(beam(l.at()));
    bool changed = false;
    for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
    {
        const int j = c + (l.isLeft() ? 0 : 3);
        if(l.value(c) == 0 || b.joint(j))
            continue;
        b.setJoint(j, true);
        changed = true;
    }
    if(changed)
        editBeam(l.at(), b);
}

void wgv_tw::setLoadValue(const int &o, const wgv_load::component &c, const double &v)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    wgv_load l(load(o));
    l.setValue(c, v);
    beginScript(tr("edit load %1").arg(o));
    editLoad(o, l);
    prepareFor(l);
    endScript();
}

void wgv_tw::setLoadTyp(const int &o, const wgv_load::form &Typn)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    const wgv_load &old = load(o);
    wgv_load l(old);
    l.setTyp(Typn);
    if(l.typ() == old.typ() || l.at() >= placeCount(l))
        return;
    if(l.isTemperature() && old.isTemperature())
        l.setP(QPointF(old.Pz(), old.Px())); // the change is saved in Px and the difference in Pz
    else if(l.isTemperature() != old.isTemperature() || l.isDisplacement() != old.isDisplacement())
    {
        l.setP(QPointF()); // a force is no temperature and no displacement
        l.setM(0);
    }
    for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
        if(!l.has(c))
            l.setValue(c, 0); // it would still act on a node
    beginScript(tr("edit load %1").arg(o));
    editLoad(o, l);
    prepareFor(l);
    endScript();
}

void wgv_tw::setPos(const int &o, const int &Pos)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    wgv_load l(load(o));
    l.setBeam(Pos);
    emit edited(o, l);
}

void wgv_tw::setLoadSet(const int &o, const int &bls)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    Q_ASSERT(!(bls < -1 || bls >= bls_n()));
    wgv_load l(load(o));
    l.setSet(bls);
    emit edited(o, l);
}

QString wgv_tw::uniqueName(const QString &name, bool cls) const
{
    // load sets are referenced by name in files, so names have to be unique
    QString n = name;
    for(int nr = 2; (cls ? getCLSIDbyName(n) : getCLSBLSbyName(n)) != -1; nr++)
        n = name + " (" + QString::number(nr) + ")";
    return n;
}

int wgv_tw::addBLS(const wgv_bls &n)
{
    wgv_bls b(n);
    b.setName(uniqueName(n.name(), false));
    if(!b.color().isValid())
        b.setColor(wgv_bls::standardColor(bls_n()));
    emit appended(b);
    return bls_n() - 1;
}

void wgv_tw::removeBLS(const int &i)
{
    Q_ASSERT(!(i < 0 || i >= bls_n()));
    emit beginS(tr("remove load set %1").arg(bls(i).name()));
    emit removed(i, bls(i));
    emit endS();
}

void wgv_tw::setBLSName(const int &i, const QString &name)
{
    Q_ASSERT(!(i < 0 || i >= bls_n()));
    if(name.isEmpty() || name == bls(i).name())
        return;
    wgv_bls b(bls(i));
    b.setName(uniqueName(name, false));
    emit edited(i, b);
}

void wgv_tw::setBLSColor(const int &i, const QColor &color)
{
    Q_ASSERT(!(i < 0 || i >= bls_n()));
    wgv_bls b(bls(i));
    b.setColor(color);
    emit edited(i, b);
}

int wgv_tw::getBLSIDbyName(const QString &name) const
{
    for(int i = 0; i < bls_n(); i++)
        if(bls(i).name() == name)
            return i;
    return -1;
}

int wgv_tw::getCLSBLSbyName(const QString &name) const
{
    const int i = getBLSIDbyName(name); // first, older files can have their own "gravity"
    return i == -1 && name == wgv_bls::gravitySet().name() ? wgv_bls::gravity : i;
}

int wgv_tw::addCLS(const wgv_cls &n)
{
    wgv_cls c(n);
    c.setName(uniqueName(n.name(), true));
    emit appended(c);
    return cls_n() - 1;
}

void wgv_tw::removeCLS(const int &i)
{
    Q_ASSERT(!(i < 0 || i >= cls_n()));
    emit removed(i, cls(i));
}

void wgv_tw::setCLSName(const int &i, const QString &name)
{
    Q_ASSERT(!(i < 0 || i >= cls_n()));
    if(name.isEmpty() || name == cls(i).name())
        return;
    wgv_cls c(cls(i));
    c.setName(uniqueName(name, true));
    emit edited(i, c);
}

void wgv_tw::addBLStoCLS(const int &clsi, const int &blsi, const double &fac)
{
    Q_ASSERT(!(clsi < 0 || clsi >= cls_n()));
    Q_ASSERT(blsi == wgv_bls::gravity || (blsi >= 0 && blsi < bls_n()));
    wgv_cls c(cls(clsi));
    c.addBLS(blsi, fac);
    emit edited(clsi, c);
}

void wgv_tw::removeBLSfromCLS(const int &clsi, const int &j)
{
    Q_ASSERT(!(clsi < 0 || clsi >= cls_n()));
    Q_ASSERT(!(j < 0 || j >= cls(clsi).count()));
    wgv_cls c(cls(clsi));
    c.removeBLS(j);
    emit edited(clsi, c);
}

void wgv_tw::setCLSFactor(const int &clsi, const int &j, const double &fac)
{
    Q_ASSERT(!(clsi < 0 || clsi >= cls_n()));
    Q_ASSERT(!(j < 0 || j >= cls(clsi).count()));
    wgv_cls c(cls(clsi));
    c.setFac(j, fac);
    emit edited(clsi, c);
}

void wgv_tw::setCLSBLS(const int &clsi, const int &j, const int &blsi)
{
    Q_ASSERT(!(clsi < 0 || clsi >= cls_n()));
    Q_ASSERT(!(j < 0 || j >= cls(clsi).count()));
    Q_ASSERT(blsi == wgv_bls::gravity || (blsi >= 0 && blsi < bls_n()));
    wgv_cls c(cls(clsi));
    c.setBLS(j, blsi);
    emit edited(clsi, c);
}

int wgv_tw::getCLSIDbyName(const QString &name) const
{
    for(int i = 0; i < cls_n(); i++)
        if(cls(i).name() == name)
            return i;
    return -1;
}

void wgv_tw::setActiveCLS(const int &i)
{
    QList<bool> active(cls_n(), false);
    if(cls_n() > 0)
        active[qBound(0, i, cls_n() - 1)] = true;
    changeActiveCLS(active);
}

void wgv_tw::setActiveCLS(const int &i, const bool &active)
{
    Q_ASSERT(!(i < 0 || i >= cls_n()));
    QList<bool> a = activeCls;
    a[i] = active;
    changeActiveCLS(a);
}

void wgv_tw::changeActiveCLS(const QList<bool> &active)
{
    if(active == activeCls)
        return;
    activeCls = active;
    applyResults();
    emit changedActiveCLS();
    emit selectionChanged(); // repaints the viewports
}

QStringList wgv_tw::activeCLSNames() const
{
    QStringList names;
    for(int i = 0; i < cls_n(); i++)
        if(isActiveCLS(i))
            names << cls(i).name();
    return names;
}

bool wgv_tw::actsInActiveCLS(const wgv_load &l) const
{
    // without combinations all loads act, see wgv::wgv()
    if(activeCLS_n() == 0)
        return true;
    for(int i = 0; i < cls_n(); i++)
        if(isActiveCLS(i) && l.set() != -1 && cls(i).facOfBLS(l.set()) != 0)
            return true;
    return false;
}

QList<wgv_load> wgv_tw::loadsAndWeight() const
{
    const double g = 9.81; // m/s^2
    QList<wgv_load> all = loads;
    // its factor is 0 in combinations without gravity
    for(int i = 0; i < beam_n() && cls_n() > 0; i++)
        all.append(wgv_load(wgv_load::uniformlyDistibutedLoad, i, 0, beam(i).Mat().rho() * beam(i).A() * g, 0, wgv_bls::gravity));
    return all;
}

const wgv_result *wgv_tw::result(const int &i) const
{
    if(!isCalc || i >= results.size() || results.at(i).nodes.size() != node_n() || results.at(i).beams.size() != beam_n())
        return nullptr;
    return &results.at(i);
}

QList<const wgv_result *> wgv_tw::activeResults() const
{
    QList<const wgv_result *> active;
    for(int i = 0; i < results.size(); i++)
        if(result(i) && (cls_n() == 0 || isActiveCLS(i)))
            active.append(result(i));
    return active;
}

void wgv_tw::setCurrentBLS(const int &i)
{
    Q_ASSERT(!(i < 0 || i >= bls_n()));
    if(i == currentBls)
        return;
    currentBls = i;
    emit changedCurrentBLS();
}

void wgv_tw::applyResults()
{
    // copy the results of the active combination to the nodes and beams
    if(!result(activeCLS()))
        return;
    const wgv_result &r = *result(activeCLS());
    for(int i = 0; i < node_n(); i++)
    {
        const wgv_node_result &nr = r.nodes.at(i);
        nodes[i].setU(nr.u, nr.w, nr.phi);
        if(nodes[i].hasbearing())
            nodes[i].bearing_editable().setR(nr.ax, nr.az, nr.am);
    }
    for(int i = 0; i < beam_n(); i++)
    {
        const wgv_beam_result &br = r.beams.at(i);
        beams[i].N() = br.N;
        beams[i].Q() = br.Q;
        beams[i].M() = br.M;
        beams[i].u() = br.u;
        beams[i].phi() = br.phi;
        beams[i].w() = br.w;
    }
}

int wgv_tw::nearestNode(const QPointF &p, const double &maxabs) const
{
    int nearest = -1;
    double distance = maxabs;
    for(int i = 0; i < node_n(); i++)
    {
        const double d = (p - node(i).toQPointF()).manhattanLength();
        if(d < distance)
        {
            nearest = i;
            distance = d;
        }
    }
    return nearest;
}

// the point of the line next to p, false if it is beyond the ends or not nearer than distance.
// distance is the one of this point afterwards
static bool isNear(const QPointF &p, const QLineF &line, double *distance, QPointF *nearest = 0)
{
    // not with the slope: rounding errors in x make it useless for vertical lines
    const QPointF d = line.p2() - line.p1();
    const double at = QPointF::dotProduct(p - line.p1(), d) / QPointF::dotProduct(d, d);
    if(!(at > 0 && at < 1)) // also for nan, the line can be a point
        return false;
    const QPointF n = line.pointAt(at);
    if((n - p).manhattanLength() >= *distance)
        return false;
    *distance = (n - p).manhattanLength();
    if(nearest)
        *nearest = n;
    return true;
}

int wgv_tw::nearestBeam(const QPointF &p, const double &maxabs, QPointF *n) const
{
    int nearest = -1;
    double distance = maxabs;
    for(int i = 0; i < beam_n(); i++)
    {
        if(isNear(p, beam(i).toQLineF(), &distance, n))
            nearest = i;
    }
    return nearest;
}

void wgv_tw::crossingBeams(const QPointF &p, const double &maxabs, int *first, int *second, QPointF *n) const
{
    QVarLengthArray<int, 16> c;
    for(int i = 0; i < beam_n(); i++)
    {
        QRectF rect = beam(i).boundingRect().normalized();
        rect.adjust(-maxabs, -maxabs, maxabs, maxabs);
        if(rect.contains(p))
            c.append(i);
    }
    for(int i = 0; i < c.size(); i++)
    {
        for(int j = i + 1; j < c.size(); j++)
        {
            QPointF cross;
            if(beam(c.at(i)).toQLineF().intersects(beam(c.at(j)).toQLineF(), &cross) == QLineF::BoundedIntersection &&
               (p - cross).manhattanLength() < maxabs)
            {
                *first = c.at(i);
                *second = c.at(j);
                if(n != 0)
                    *n = cross;
                return;
            }
        }
    }
    *first = -1;
    *second = -1;
}

int wgv_tw::nearestLoad(const QPointF &p, const double &maxabs) const
{
    double distance = maxabs;
    for(int i = 0; i < load_n(); i++)
    {
        const wgv_load &l = load(i);
        if(!l.isOnBeam() && isNear(p, QLineF(l.shape().value(0), l.shape().value(1)), &distance))
            return i;
        if(l.isDistributed() && l.shape().containsPoint(p, Qt::OddEvenFill))
            return i;
    }
    return -1;
}

std::vector<wgv_dof> wgv_tw::dofs(int *free_n) const
{
    std::vector<wgv_dof> all, locked;
    for(int i = 0; i < 3 * node_n(); i++)
    {
        const wgv_node &n = node(i / 3);
        const bool isLocked = n.hasbearing() && n.bearing().fixed(i % 3);
        (isLocked ? locked : all).push_back({i / 3, -1, i % 3});
    }
    for(int i = 0; i < 6 * beam_n(); i++)
        if(beam(i / 6).joint(i % 6))
            all.push_back({-1, i / 6, i % 6});
    *free_n = all.size();
    all.insert(all.end(), locked.begin(), locked.end());
    return all;
}

int wgv_tw::reaction_n() const
{
    int count = 0;
    for(const wgv_node &n : nodes)
        for(int i = 0; i < 3 && n.hasbearing(); i++)
            count += n.bearing().fixed(i) || n.bearing().c(i) != 0;
    return count;
}

int wgv_tw::hinge_n() const
{
    int count = 0;
    for(const wgv_beam &b : beams)
        for(int i = 0; i < 6; i++)
            count += b.joint(i) && b.spring(i) == 0;
    return count;
}

void wgv_tw::selectAll()
{
    for(int i = 0; i < nodes.size(); i++)
    {
        nodes[i].select();
    }
    for(int i = 0; i < beams.size(); i++)
    {
        beams[i].select();
    }
    for(int i = 0; i < loads.size(); i++)
    {
        loads[i].select();
    }
    emit selectionChanged();
}

void wgv_tw::deselectAll()
{
    {
        for(int i = 0; i < nodes.size(); i++)
        {
            nodes[i].select(false);
        }
        for(int i = 0; i < beams.size(); i++)
        {
            beams[i].select(false);
        }
        for(int i = 0; i < loads.size(); i++)
        {
            loads[i].select(false);
        }
    }
    emit selectionChanged();
}

void wgv_tw::invertSelection()
{
    {
        for(int i = 0; i < nodes.size(); i++)
        {
            nodes[i].select(!nodes.at(i).isSelected());
        }
        for(int i = 0; i < beams.size(); i++)
        {
            beams[i].select(!beams.at(i).isSelected());
        }
        for(int i = 0; i < loads.size(); i++)
        {
            loads[i].select(!loads.at(i).isSelected());
        }
    }
    emit selectionChanged();
}

void wgv_tw::selectRect(const QRectF &r, bool keepSelect)
{
    for(int i = 0; i < node_n(); i++)
    {
        if(r.contains(node(i).toQPointF()))
        {
            nodes[i].select();
            if(node(i).hasbearing())
                nodes[i].bearing_editable().select();
        }
        else if(node(i).isSelected())
        {
            nodes[i].select(keepSelect);
            if(node(i).hasbearing())
                nodes[i].bearing_editable().select(keepSelect);
        }
    }
    for(int i = 0; i < beam_n(); i++)
    {
        if(r.contains(beam(i).leftNode().toQPointF()) ||
           r.contains(beam(i).rightNode().toQPointF()))
        {
            beams[i].select(true);
            continue;
        }

        QRectF bR = QRectF(beam(i).leftNode().toQPointF(),
                           beam(i).rightNode().toQPointF());
        bR = bR.normalized();
        bR.adjust(-0.01, -0.01, 0.01, 0.01);

        if(r.intersects(bR))
        {
            if(qFuzzyCompare(beam(i).leftNode().x(), beam(i).rightNode().x()) ||
               qFuzzyCompare(beam(i).leftNode().z(), beam(i).rightNode().z()))
            {
                beams[i].select(true);
                continue;
            }

            double m = (beams[i].rightNode().z() - beams[i].leftNode().z()) /
                       (beams[i].rightNode().x() - beams[i].leftNode().x());
            double b = beams[i].leftNode().z() - beams[i].leftNode().x() * m;
            double y;
            // does the line through the beam cross a side of the rectangle?
            y = m * r.left() + b; // y = m*x + b
            if(y <= r.bottom() && y >= r.top())
            {
                beams[i].select(true);
                continue;
            }

            y = m * r.right() + b; // y = m*x + b
            if(y <= r.bottom() && y >= r.top())
            {
                beams[i].select(true);
                continue;
            }

            double &x = y;         // reuse y as x
            x = (r.top() - b) / m; // x = (y-b)/m
            if(x <= r.right() && x >= r.left())
            {
                beams[i].select(true);
                continue;
            }

            // a line that crosses the last side also crosses another one
        }

        if(beam(i).isSelected())
            beams[i].select(keepSelect);
    }
    for(int i = 0; i < load_n(); i++)
    {
        if(load(i).isTemperature())
        {
            if(r.contains(beam(load(i).at()).middleP()))
                loads[i].select(true);
            else if(load(i).isSelected())
                loads[i].select(keepSelect);
            continue;
        }
        else if(load(i).isDouble())
        {
            const wgv_beam &b = beam(load(i).at());
            if(r.contains((load(i).isLeft() ? b.leftNode() : b.rightNode()).toQPointF()))
                loads[i].select(true);
            else if(load(i).isSelected())
                loads[i].select(keepSelect);
        }
        else if(!load(i).isOnBeam() && load(i).has(wgv_load::Phi))
        {
            if(r.contains(node(load(i).at()).toQPointF()))
                loads[i].select(true);
            else if(load(i).isSelected())
                loads[i].select(keepSelect);
        }
        else if(load(i).shape().boundingRect().normalized().adjusted(-0.01, -0.01, 0.01, 0.01).intersects(r) ||
                load(i).shape().boundingRect().normalized().adjusted(-0.01, -0.01, 0.01, 0.01).contains(r) ||
                r.contains(load(i).shape().boundingRect().normalized().adjusted(-0.01, -0.01, 0.01, 0.01)))
        {
            loads[i].select();
        }
        else if(load(i).isSelected())
            loads[i].select(keepSelect);
    }

    emit selectionChanged();
}

QRectF wgv_tw::boundingRect(const bool &alsoLoads) const
{
    calculateShapes();
    if(node_n() < 1)
        return QRectF(0, 0, 0, 0);
    QRectF bound(node(0).toQPointF(), QSizeF(0.0001, 0.0001));
    foreach(wgv_node n, nodes)
    {
        bound.setLeft(qMin(bound.left(), n.x()));
        bound.setRight(qMax(bound.right(), n.x()));
        bound.setTop(qMin(bound.top(), n.z()));
        bound.setBottom(qMax(bound.bottom(), n.z()));
    }
    if(alsoLoads)
    {
        for(int i = 0; i < load_n(); i++)
        {
            if(load(i).isDistributed())
            {
                for(int n = 1; n < 3; n++)
                {
                    bound.setLeft(qMin(bound.left(), load(i).shape()[n].x()));
                    bound.setRight(qMax(bound.right(), load(i).shape()[n].x()));
                    bound.setTop(qMin(bound.top(), load(i).shape()[n].y()));
                    bound.setBottom(qMax(bound.bottom(), load(i).shape()[n].y()));
                }
            }
            if(!load(i).isOnBeam() && !load(i).shape().isEmpty())
            {
                bound.setLeft(qMin(bound.left(), load(i).shape()[1].x()));
                bound.setRight(qMax(bound.right(), load(i).shape()[1].x()));
                bound.setTop(qMin(bound.top(), load(i).shape()[1].y()));
                bound.setBottom(qMax(bound.bottom(), load(i).shape()[1].y()));
            }
        }
    }
    return bound.normalized();
}

double wgv_tw::mMax() const
{
    double m = 0;
    foreach(wgv_load l, loads)
    {
        if(l.isDouble() || l.typ() == wgv_load::moment)
            m = qMax(m, fabs(l.M()));
    }
    if(isCalculated())
        m = qMax(m, globalMMax);
    return m;
}

// the biggest line load or the biggest force of the others
static double biggestLoad(const QList<wgv_load> &loads, bool lineLoads)
{
    double p = 0;
    for(const wgv_load &l : loads)
    {
        if(lineLoads ? l.isDistributed() : l.isDouble() || l.typ() == wgv_load::nodeLoad)
            p = qMax(p, std::hypot(l.Px(), l.Pz()));
    }
    return p;
}

double wgv_tw::pMax() const
{
    const double p = biggestLoad(loads, false);
    return isCalculated() ? qMax(p, globalPMax) : p;
}

double wgv_tw::lineLoadMax() const
{
    return biggestLoad(loads, true);
}

double wgv_tw::uMax() const
{
    double u = globalUMax;
    for(const wgv_load &l : loads)
        if(l.typ() == wgv_load::forcedDisplacement)
            u = qMax(u, std::hypot(l.Px(), l.Pz()));
    return u;
}

bool wgv_tw::isSelectionEmpty() const
{
    for(int i = 0; i < node_n(); i++)
    {
        // a support can be selected alone in the tree
        if(node(i).isSelected() || (node(i).hasbearing() && node(i).bearing().isSelected()))
            return false;
    }
    for(int i = 0; i < beam_n(); i++)
    {
        if(beam(i).isSelected())
            return false;
    }
    for(int i = 0; i < load_n(); i++)
    {
        if(load(i).isSelected())
            return false;
    }
    return true;
}

void wgv_tw::deleteSelection()
{
    if(isSelectionEmpty())
        return;
    beginS(tr("delete"));
    for(int i = 0; i < load_n();)
    {
        if(load(i).isSelected())
        {
            removeLoad(i);
        }
        else
        {
            i++;
        }
    }

    for(int i = 0; i < beam_n();)
    {
        if(beam(i).isSelected())
        {
            removeBeam(i);
        }
        else
        {
            i++;
        }
    }

    for(int i = 0; i < node_n();)
    {
        if(node(i).isSelected())
        {
            removeNode(i);
        }
        else
        {
            if(node(i).hasbearing() && node(i).bearing().isSelected()) // alone, only in the tree
                setBearing(i, wgv_bearing());
            i++;
        }
    }
    endS();
}

// max is the biggest value that is drawn with this scale
void wgv_tw::setScale(double *scale, const double &max, const double &s)
{
    if(!qIsFinite(s) || max * s > 5000)
        return;
    *scale = s;
    emit changedScale();
}

void wgv_tw::calculateShapes() const
{
    wgv_tw *t = const_cast<wgv_tw *>(this);
    QMap<int, QLineF> line; // the next load on a beam is drawn on the last one
    for(int i = 0; i < load_n(); i++)
    {
        const wgv_load &l = load(i);
        if(l.isDistributed())
        {
            const QPolygonF shape = l.outline(line.value(l.at(), beam(l.at()).toQLineF()), scaleLineLoad());
            line.insert(l.at(), QLineF(shape[1], shape[2]));
            t->loads[i].setShape(shape);
        }
        else if(l.typ() == wgv_load::nodeLoad)
        {
            const QPointF p = node(l.at()).toQPointF();
            t->loads[i].setShape(QPolygonF({p, p - QPointF(l.Px(), l.Pz()) * scaleP()}));
        }
        else if(l.typ() == wgv_load::forcedDisplacement)
        {
            const QPointF p = node(l.at()).toQPointF();
            t->loads[i].setShape(QPolygonF({p, p + QPointF(l.Px(), l.Pz()) * scaleU()}));
        }
        else // it can have been a force before
            t->loads[i].setShape(QPolygonF());
    }
}

void wgv_tw::mergeWith(wgv_tw *tw, QPointF dp)
{
    emit beginS(tr("paste"));
    QMap<int, int> n;
    int beamCount = beam_n();

    for(int i = 0; i < tw->node_n(); i++)
    {
        tw->nodes[i].setX(tw->node(i).x() + dp.x());
        tw->nodes[i].setZ(tw->node(i).z() + dp.y());
    }

    if(node_n() == 0)
    {
        for(int i = 0; i < tw->node_n(); i++)
        {
            n.insert(i, addNode(tw->node(i)));
        }
    }
    else
    {
        for(int i = 0; i < tw->node_n(); i++)
        {
            for(int j = 0; j < node_n(); j++)
            {
                if(qFuzzyCompare(tw->node(i).x(), node(j).x()) &&
                   qFuzzyCompare(tw->node(i).z(), node(j).z()))
                {
                    if(tw->node(i).hasbearing())
                        setBearing(j, tw->node(i).bearing());
                    n.insert(i, j);
                    break;
                }
                else if(j == node_n() - 1)
                {
                    n.insert(i, addNode(tw->node(i)));
                }
            }
        }
    }

    for(int i = 0; i < tw->beam_n(); i++)
    {
        wgv_beam b(tw->beam(i));
        b.setLeftNode(n.value(b.leftNodeI(), -1));
        b.setRightNode(n.value(b.rightNodeI(), -1));

        Q_ASSERT(tw->beam(i).leftNodeI() != -1);
        Q_ASSERT(tw->beam(i).rightNodeI() != -1);

        b.setParent(this);
        addBeam(b);
    }
    // load sets of the pasted structure, matched by name
    QMap<int, int> blsMap;
    for(int i = 0; i < tw->bls_n(); i++)
    {
        int j = getBLSIDbyName(tw->bls(i).name());
        if(j == -1)
            j = addBLS(tw->bls(i));
        blsMap.insert(i, j);
    }

    for(int i = 0; i < tw->load_n(); i++)
    {
        wgv_load l = tw->load(i);
        l.setBeam(l.isOnBeam() ? l.at() + beamCount : n.value(l.at()));
        l.setSet(blsMap.value(l.set(), -1));
        addLoad(l);
    }

    emit endS();
}
