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

#include "structure.h"

#include <algorithm>

Structure::Structure() :
    QObject()
{
    isCalc = false;
    currentSet = -1;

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

    connect(&LIB, SIGNAL(materialEdited(int)),
                         this, SLOT(resetCals()));

    connect(&LIB, SIGNAL(crossSectionEdited(int)),
                         this, SLOT(resetCals()));
}

bool Structure::isCalculated() const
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

void Structure::commandEdit(const int &k, const Node &n)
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

void Structure::commandRemove(const int &k, const Node &)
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

void Structure::commandInsert(const int &o, const Node &n)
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

void Structure::commandEdit(const int &o, const Beam &n)
{
    resetCals();
    beams[o] = n;
    emit changedBeam(o);
}

void Structure::commandRemove(const int &o, const Beam &)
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

void Structure::commandInsert(const int &o, const Beam &n)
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

void Structure::commandEdit(const int &o, const Load &n)
{
    resetCals();
    loads[o] = n;
    emit changedLoad(o);
}

void Structure::commandRemove(const int &o, const Load &)
{
    resetCals();
    loads.removeAt(o);
    followRemove(&lOLoad, o);
    emit erasedLoad(o);
}

void Structure::commandInsert(const int &o, const Load &n)
{
    resetCals();
    loads.insert(o, n);
    followInsert(&lOLoad, o);
    emit addedLoad(o);
}

void Structure::commandEdit(const int &o, const LoadSet &n)
{
    // only name and color, the results stay valid
    loadSets[o] = n;
    emit changedLoadSet(o);
}

void Structure::commandRemove(const int &o, const LoadSet &)
{
    // the loads of this set lose it, the combinations drop it (undoable)
    for(int i = 0; i < load_n(); i++)
    {
        if(load(i).set() == o)
        {
            Load l(load(i));
            l.setSet(-1);
            emit edited(i, l);
        }
    }
    for(int i = 0; i < combination_n(); i++)
    {
        if(combination(i).contains(o))
        {
            Combination c(combination(i));
            for(int j = c.count() - 1; j >= 0; j--)
                if(c.loadSet(j) == o)
                    c.removeLoadSet(j);
            emit edited(i, c);
        }
    }

    // the following sets move down
    // (all of it before any signal, the indices have to fit to the list)
    loadSets.removeAt(o);
    for(int i = 0; i < load_n(); i++)
        if(load(i).set() > o)
            loads[i].setSet(load(i).set() - 1);
    for(int i = 0; i < combination_n(); i++)
        for(int j = 0; j < combination(i).count(); j++)
            if(combination(i).loadSet(j) > o)
                combinations[i].setLoadSet(j, combination(i).loadSet(j) - 1);
    if(currentSet > o || currentSet >= loadSet_n())
        currentSet--; //-1 after the last one
    emit erasedLoadSet(o);
}

void Structure::commandInsert(const int &o, const LoadSet &n)
{
    loadSets.insert(o, n);

    // the following sets move up
    for(int i = 0; i < load_n(); i++)
        if(!(load(i).set() < o))
            loads[i].setSet(load(i).set() + 1);
    for(int i = 0; i < combination_n(); i++)
        for(int j = 0; j < combination(i).count(); j++)
            if(!(combination(i).loadSet(j) < o))
                combinations[i].setLoadSet(j, combination(i).loadSet(j) + 1);
    if(currentSet >= o || currentSet == -1)
        currentSet++; // 0 for the first one
    emit addedLoadSet(o);
}

void Structure::commandEdit(const int &o, const Combination &n)
{
    bool sameCombination = (combination(o).count() == n.count());
    for(int j = 0; sameCombination && j < n.count(); j++)
        sameCombination = (combination(o).loadSet(j) == n.loadSet(j) && combination(o).fac(j) == n.fac(j));
    if(!sameCombination)
    {
        resetCals();
    }
    combinations[o] = n;
    emit changedCombination(o);
}

void Structure::commandRemove(const int &o, const Combination &)
{
    resetCals();
    combinations.removeAt(o);
    if(activeCombinations.takeAt(o) && !activeCombinations.contains(true) && combination_n() > 0)
        activeCombinations[qMin(o, combination_n() - 1)] = true; // show its neighbour instead
    emit erasedCombination(o);
}

void Structure::commandInsert(const int &o, const Combination &n)
{
    resetCals();
    combinations.insert(o, n);
    activeCombinations.insert(o, combination_n() == 1); // the first one is shown at once
    emit addedCombination(o);
}

int Structure::addNode(const Node &n)
{
    isCalc = false;
    calculationThread = 0;
    emit appended(n);
    return node_n() - 1;
}

void Structure::editNode(const int &k, const Node &n)
{
    Q_ASSERT(!(k < 0 || k >= node_n()));
    emit edited(k, n);
}

void Structure::setSupport(const int &k, const Support &b)
{
    Q_ASSERT(!(k < 0 || k >= node_n()));
    Node after = nodes[k];
    if(b.form() == Support::NoBear)
        after.removeSupport();
    else
        after.setSupport(b);
    beginScript(tr("edit node %1").arg(k));
    emit edited(k, after);
    for(int i = load_n() - 1; i >= 0; i--)
    {
        const Load l = load(i);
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
        d = Load(l.typ(), k, d[0], d[1], d[2]).turned(-b.angle());
        if(qFuzzyIsNull(d[0]) && qFuzzyIsNull(d[1]) && qFuzzyIsNull(d[2]))
            removeLoad(i);
        else
            editLoad(i, Load(l.typ(), k, d[0], d[1], d[2], l.set()));
    }
    endScript();
}

void Structure::removeNode(const int &o)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    emit beginS(tr("remove node %1").arg(o));
    emit removed(o, nodes.at(o));
    emit endS();
}

void Structure::setX(const int &o, const double &xn)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    Node n(node(o));
    n.setX(xn);
    emit edited(o, n);
}

void Structure::setZ(const int &o, const double &zn)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    Node n(node(o));
    n.setZ(zn);
    emit edited(o, n);
}

void Structure::setAngle(const int &o, const double &alphan)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    Support b = node(o).support();
    b.setAngle(alphan);
    setSupport(o, b);
}

void Structure::moveNode(const int &o, const QPointF &p)
{
    Q_ASSERT(!(o < 0 || o >= node_n()));
    Node after = nodes[o];
    after.setX(p.x());
    after.setZ(p.y());
    emit edited(o, after);
}

int Structure::addBeam(const Beam &n)
{
    if(n.leftNodeI() == n.rightNodeI())
        return -1;
    emit appended(n);
    return beam_n() - 1;
}

void Structure::editBeam(const int &o, const Beam &n)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    emit edited(o, n);
}

void Structure::removeBeam(const int &o)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    emit beginS(tr("remove beam %1").arg(o));
    emit removed(o, beams.at(o));
    emit endS();
}

void Structure::setLeft(const int &o, const int &Ln)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    Q_ASSERT(!(Ln < 0 || Ln >= node_n()));
    Beam b(beam(o));
    b.setLeftNode(Ln);
    emit edited(o, b);
}

void Structure::setRight(const int &o, const int &Rn)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    Q_ASSERT(!(Rn < 0 || Rn >= node_n()));
    Beam b(beam(o));
    b.setRightNode(Rn);
    emit edited(o, b);
}

void Structure::setJoint(const int &beamnr, const int &pos, const bool &thereIsAJoint)
{
    Q_ASSERT(!(beamnr < 0 || beamnr >= beam_n()));
    Beam b(beams[beamnr]);
    b.setJoint(pos, thereIsAJoint);
    emit edited(beamnr, b);
}

void Structure::setSpring(const int &beamnr, const int &pos, const double &c_f)
{
    Q_ASSERT(!(beamnr < 0 || beamnr >= beam_n()));
    Beam b(beams[beamnr]);
    b.setSpring(pos, c_f);
    emit edited(beamnr, b);
}

void Structure::setMaterial(const int &o, const int &index)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    Beam b(beams[o]);
    b.setMaterial(index);
    emit edited(o, b);
}

void Structure::setCrossSection(const int &o, const int &index)
{
    Q_ASSERT(!(o < 0 || o >= beam_n()));
    Beam b(beams[o]);
    b.setCrossSection(index);
    emit edited(o, b);
}

void Structure::setMaterial(const int &o, const QString &name)
{
    setMaterial(o, LIB.IndexFromMaterialByName(name));
}

void Structure::setCrossSection(const int &o, const QString &name)
{
    setCrossSection(o, LIB.IndexFromCrossSectionByName(name));
}

// All these beams get the same new node at p, its number is returned. The old
// beam is the left part, the right one is new. The hinges stay at the outer ends
// and the loads where they are.
int Structure::splitBeams(const QList<int> &which, const QPointF &p)
{
    beginScript(tr("insert node into beam"));
    const int newNode = addNode(Node(p.x(), p.y()));
    for(const int &i : which)
    {
        const double at = QLineF(beam(i).leftNode().toQPointF(), p).length() / beam(i).l();
        Beam left(beam(i)), right(beam(i));
        left.setRightNode(newNode);
        right.setLeftNode(newNode);
        for(int j = 0; j < 3; j++)
        {
            left.setJoint(Beam::Nr + j, false);
            right.setJoint(Beam::Nl + j, false);
        }
        editBeam(i, left);
        splitLoads(i, addBeam(right), at);
    }
    endScript();
    return newNode;
}

static Load partOfLoad(Load l, const int &beam, const Load::form &typ, const double &factor)
{
    l.setBeam(beam);
    l.setTyp(typ);
    l.setP(QPointF(l.Px(), l.Pz()) * factor);
    return l;
}

// The loads of the beam left, that was split at (0 to 1) of its old length.
// A triangle is a triangle on one part and a trapezoid on the other one.
void Structure::splitLoads(const int &left, const int &right, const double &at)
{
    const int n = load_n(); // the new loads are behind the old ones
    for(int i = 0; i < n; i++)
    {
        const Load l(load(i));
        if(!l.isOnBeam() || l.at() != left)
            continue;
        switch(l.typ())
        {
        case Load::doubleLoadLeft:
        case Load::doubleMomentLeft:
            break;
        case Load::doubleLoadRight:
        case Load::doubleMomentRight:
            setPos(i, right);
            break;
        case Load::increasingLinearLoad:
            editLoad(i, partOfLoad(l, left, l.typ(), at));
            addLoad(partOfLoad(l, right, Load::uniformlyDistibutedLoad, at));
            addLoad(partOfLoad(l, right, l.typ(), 1 - at));
            break;
        case Load::decreasingLinearLoad:
            editLoad(i, partOfLoad(l, left, Load::uniformlyDistibutedLoad, 1 - at));
            addLoad(partOfLoad(l, left, l.typ(), at));
            addLoad(partOfLoad(l, right, l.typ(), 1 - at));
            break;
        default: // uniform loads and temperatures
            addLoad(partOfLoad(l, right, l.typ(), 1));
        }
    }
}

int Structure::addLoad(const Load &n)
{
    emit appended(n);
    return load_n() - 1;
}

void Structure::editLoad(const int &o, const Load &n)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    emit edited(o, n);
}

void Structure::removeLoad(const int &o)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    emit removed(o, loads.at(o));
}

void Structure::prepareFor(const Load &l)
{
    if(l.isDisplacement())
    {
        Node n(node(l.at()));
        Support b = n.hasSupport() ? n.support() : Support();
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
            setSupport(l.at(), b);
        return;
    }
    if(!l.isDouble())
        return;
    Beam b(beam(l.at()));
    bool changed = false;
    for(const Load::component c : {Load::X, Load::Z, Load::Phi})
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

void Structure::setLoadValue(const int &o, const Load::component &c, const double &v)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    Load l(load(o));
    l.setValue(c, v);
    beginScript(tr("edit load %1").arg(o));
    editLoad(o, l);
    prepareFor(l);
    endScript();
}

void Structure::setLoadTyp(const int &o, const Load::form &Typn)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    const Load &old = load(o);
    Load l(old);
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
    for(const Load::component c : {Load::X, Load::Z, Load::Phi})
        if(!l.has(c))
            l.setValue(c, 0); // it would still act on a node
    beginScript(tr("edit load %1").arg(o));
    editLoad(o, l);
    prepareFor(l);
    endScript();
}

void Structure::setPos(const int &o, const int &Pos)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    Load l(load(o));
    l.setBeam(Pos);
    emit edited(o, l);
}

void Structure::setLoadSet(const int &o, const int &loadSet)
{
    Q_ASSERT(!(o < 0 || o >= load_n()));
    Q_ASSERT(!(loadSet < -1 || loadSet >= loadSet_n()));
    Load l(load(o));
    l.setSet(loadSet);
    emit edited(o, l);
}

QString Structure::uniqueName(const QString &name, bool combination) const
{
    // load sets are referenced by name in files, so names have to be unique
    QString n = name;
    for(int nr = 2; (combination ? getCombinationIDbyName(n) : getCombinedSetByName(n)) != -1; nr++)
        n = name + " (" + QString::number(nr) + ")";
    return n;
}

int Structure::addLoadSet(const LoadSet &n)
{
    LoadSet b(n);
    b.setName(uniqueName(n.name(), false));
    if(!b.color().isValid())
        b.setColor(LoadSet::standardColor(loadSet_n()));
    emit appended(b);
    return loadSet_n() - 1;
}

void Structure::removeLoadSet(const int &i)
{
    Q_ASSERT(!(i < 0 || i >= loadSet_n()));
    emit beginS(tr("remove load set %1").arg(loadSet(i).name()));
    emit removed(i, loadSet(i));
    emit endS();
}

void Structure::setLoadSetName(const int &i, const QString &name)
{
    Q_ASSERT(!(i < 0 || i >= loadSet_n()));
    if(name.isEmpty() || name == loadSet(i).name())
        return;
    LoadSet b(loadSet(i));
    b.setName(uniqueName(name, false));
    emit edited(i, b);
}

void Structure::setLoadSetColor(const int &i, const QColor &color)
{
    Q_ASSERT(!(i < 0 || i >= loadSet_n()));
    LoadSet b(loadSet(i));
    b.setColor(color);
    emit edited(i, b);
}

int Structure::getLoadSetIDbyName(const QString &name) const
{
    for(int i = 0; i < loadSet_n(); i++)
        if(loadSet(i).name() == name)
            return i;
    return -1;
}

int Structure::getCombinedSetByName(const QString &name) const
{
    const int i = getLoadSetIDbyName(name); // first, older files can have their own "gravity"
    return i == -1 && name == LoadSet::gravitySet().name() ? LoadSet::gravity : i;
}

int Structure::addCombination(const Combination &n)
{
    Combination c(n);
    c.setName(uniqueName(n.name(), true));
    emit appended(c);
    return combination_n() - 1;
}

void Structure::removeCombination(const int &i)
{
    Q_ASSERT(!(i < 0 || i >= combination_n()));
    emit removed(i, combination(i));
}

void Structure::setCombinationName(const int &i, const QString &name)
{
    Q_ASSERT(!(i < 0 || i >= combination_n()));
    if(name.isEmpty() || name == combination(i).name())
        return;
    Combination c(combination(i));
    c.setName(uniqueName(name, true));
    emit edited(i, c);
}

void Structure::addLoadSetToCombination(const int &combinationI, const int &loadSetI, const double &fac)
{
    Q_ASSERT(!(combinationI < 0 || combinationI >= combination_n()));
    Q_ASSERT(loadSetI == LoadSet::gravity || (loadSetI >= 0 && loadSetI < loadSet_n()));
    Combination c(combination(combinationI));
    c.addLoadSet(loadSetI, fac);
    emit edited(combinationI, c);
}

void Structure::removeLoadSetFromCombination(const int &combinationI, const int &j)
{
    Q_ASSERT(!(combinationI < 0 || combinationI >= combination_n()));
    Q_ASSERT(!(j < 0 || j >= combination(combinationI).count()));
    Combination c(combination(combinationI));
    c.removeLoadSet(j);
    emit edited(combinationI, c);
}

void Structure::setCombinationFactor(const int &combinationI, const int &j, const double &fac)
{
    Q_ASSERT(!(combinationI < 0 || combinationI >= combination_n()));
    Q_ASSERT(!(j < 0 || j >= combination(combinationI).count()));
    Combination c(combination(combinationI));
    c.setFac(j, fac);
    emit edited(combinationI, c);
}

void Structure::setCombinedSet(const int &combinationI, const int &j, const int &loadSetI)
{
    Q_ASSERT(!(combinationI < 0 || combinationI >= combination_n()));
    Q_ASSERT(!(j < 0 || j >= combination(combinationI).count()));
    Q_ASSERT(loadSetI == LoadSet::gravity || (loadSetI >= 0 && loadSetI < loadSet_n()));
    Combination c(combination(combinationI));
    c.setLoadSet(j, loadSetI);
    emit edited(combinationI, c);
}

int Structure::getCombinationIDbyName(const QString &name) const
{
    for(int i = 0; i < combination_n(); i++)
        if(combination(i).name() == name)
            return i;
    return -1;
}

void Structure::setActiveCombination(const int &i)
{
    QList<bool> active(combination_n(), false);
    if(combination_n() > 0)
        active[qBound(0, i, combination_n() - 1)] = true;
    changeActiveCombination(active);
}

void Structure::setActiveCombination(const int &i, const bool &active)
{
    Q_ASSERT(!(i < 0 || i >= combination_n()));
    QList<bool> a = activeCombinations;
    a[i] = active;
    changeActiveCombination(a);
}

void Structure::changeActiveCombination(const QList<bool> &active)
{
    if(active == activeCombinations)
        return;
    activeCombinations = active;
    applyResults();
    emit changedActiveCombination();
    emit selectionChanged(); // repaints the viewports
}

QStringList Structure::activeCombinationNames() const
{
    QStringList names;
    for(int i = 0; i < combination_n(); i++)
        if(isActiveCombination(i))
            names << combination(i).name();
    return names;
}

bool Structure::actsInActiveCombination(const Load &l) const
{
    // without combinations all loads act, see Solver::Solver()
    if(activeCombination_n() == 0)
        return true;
    for(int i = 0; i < combination_n(); i++)
        if(isActiveCombination(i) && l.set() != -1 && combination(i).facOfLoadSet(l.set()) != 0)
            return true;
    return false;
}

QList<Load> Structure::loadsAndWeight() const
{
    const double g = 9.81; // m/s^2
    QList<Load> all = loads;
    // its factor is 0 in combinations without gravity
    for(int i = 0; i < beam_n() && combination_n() > 0; i++)
        all.append(Load(Load::uniformlyDistibutedLoad, i, 0, beam(i).material().rho() * beam(i).A() * g, 0, LoadSet::gravity));
    return all;
}

const Result *Structure::result(const int &i) const
{
    if(!isCalc || i >= results.size() || results.at(i).nodes.size() != node_n() || results.at(i).beams.size() != beam_n())
        return nullptr;
    return &results.at(i);
}

QList<const Result *> Structure::activeResults() const
{
    QList<const Result *> active;
    for(int i = 0; i < results.size(); i++)
        if(result(i) && (combination_n() == 0 || isActiveCombination(i)))
            active.append(result(i));
    return active;
}

void Structure::setCurrentLoadSet(const int &i)
{
    Q_ASSERT(!(i < 0 || i >= loadSet_n()));
    if(i == currentSet)
        return;
    currentSet = i;
    emit changedCurrentLoadSet();
}

void Structure::applyResults()
{
    // copy the results of the active combination to the nodes and beams
    if(!result(activeCombination()))
        return;
    const Result &r = *result(activeCombination());
    for(int i = 0; i < node_n(); i++)
    {
        const NodeResult &nr = r.nodes.at(i);
        nodes[i].setU(nr.u, nr.w, nr.phi);
        if(nodes[i].hasSupport())
            nodes[i].support_editable().setR(nr.ax, nr.az, nr.am);
    }
    for(int i = 0; i < beam_n(); i++)
    {
        const BeamResult &br = r.beams.at(i);
        beams[i].N() = br.N;
        beams[i].Q() = br.Q;
        beams[i].M() = br.M;
        beams[i].u() = br.u;
        beams[i].phi() = br.phi;
        beams[i].w() = br.w;
    }
}

int Structure::nearestNode(const QPointF &p, const double &maxabs) const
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

int Structure::nearestBeam(const QPointF &p, const double &maxabs, QPointF *n) const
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

void Structure::crossingBeams(const QPointF &p, const double &maxabs, int *first, int *second, QPointF *n) const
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

int Structure::nearestLoad(const QPointF &p, const double &maxabs) const
{
    double distance = maxabs;
    for(int i = 0; i < load_n(); i++)
    {
        const Load &l = load(i);
        if(!l.isOnBeam() && isNear(p, QLineF(l.shape().value(0), l.shape().value(1)), &distance))
            return i;
        if(l.isDistributed() && l.shape().containsPoint(p, Qt::OddEvenFill))
            return i;
    }
    return -1;
}

std::vector<Dof> Structure::dofs(int *free_n) const
{
    std::vector<Dof> all, locked;
    for(int i = 0; i < 3 * node_n(); i++)
    {
        const Node &n = node(i / 3);
        const bool isLocked = n.hasSupport() && n.support().fixed(i % 3);
        (isLocked ? locked : all).push_back({i / 3, -1, i % 3});
    }
    for(int i = 0; i < 6 * beam_n(); i++)
        if(beam(i / 6).joint(i % 6))
            all.push_back({-1, i / 6, i % 6});
    *free_n = all.size();
    all.insert(all.end(), locked.begin(), locked.end());
    return all;
}

int Structure::reaction_n() const
{
    int count = 0;
    for(const Node &n : nodes)
        for(int i = 0; i < 3 && n.hasSupport(); i++)
            count += n.support().fixed(i) || n.support().c(i) != 0;
    return count;
}

int Structure::hinge_n() const
{
    int count = 0;
    for(const Beam &b : beams)
        for(int i = 0; i < 6; i++)
            count += b.joint(i) && b.spring(i) == 0;
    return count;
}

QStringList Structure::warnings() const
{
    if(indeterminacy() < 0)
        return {tr("The structure is unstable: there are not enough supports or beams, or too many hinges.")};
    if(steps_.movable < 0)
        return {};
    const Dof &d = steps_.dofs[steps_.movable];
    const QString what = d.beam < 0      ? tr("node #%1").arg(d.node) :
                         d.direction < 3 ? tr("the left end of beam #%1").arg(d.beam) :
                                           tr("the right end of beam #%1").arg(d.beam);
    return {tr("The structure is unstable: for example %1 can %2.").arg(what, d.direction % 3 == 2 ? tr("turn") : tr("move"))};
}

template <typename F>
void Structure::selectEach(const F &isToSelect)
{
    for(Node &n : nodes)
        n.select(isToSelect(n));
    for(Beam &b : beams)
        b.select(isToSelect(b));
    for(Load &l : loads)
        l.select(isToSelect(l));
    emit selectionChanged();
}

void Structure::selectAll()
{
    selectEach([](const auto &)
               { return true; });
}

void Structure::deselectAll()
{
    selectEach([](const auto &)
               { return false; });
}

void Structure::invertSelection()
{
    selectEach([](const auto &object)
               { return !object.isSelected(); });
}

void Structure::selectRect(const QRectF &r, bool keepSelect)
{
    selectEach([&](const auto &object)
               { return isIn(r, object) || (keepSelect && object.isSelected()); });
}

bool Structure::isIn(const QRectF &r, const Node &n) const
{
    return r.contains(n.toQPointF());
}

bool Structure::isIn(const QRectF &r, const Beam &b) const
{
    const QLineF line = b.toQLineF();
    // a line that passes through a rectangle crosses one of its diagonals
    return r.contains(line.p1()) || r.contains(line.p2()) ||
           line.intersects(QLineF(r.topLeft(), r.bottomRight())) == QLineF::BoundedIntersection ||
           line.intersects(QLineF(r.topRight(), r.bottomLeft())) == QLineF::BoundedIntersection;
}

bool Structure::isIn(const QRectF &r, const Load &l) const
{
    if(l.isTemperature())
        return r.contains(beam(l.at()).middleP());
    if(l.isDouble())
        return isIn(r, l.isLeft() ? beam(l.at()).leftNode() : beam(l.at()).rightNode());
    if(l.has(Load::Phi))
        return isIn(r, node(l.at()));
    return l.shape().boundingRect().adjusted(-0.01, -0.01, 0.01, 0.01).intersects(r);
}

QRectF Structure::boundingRect(const bool &alsoLoads) const
{
    calculateShapes();
    if(node_n() < 1)
        return QRectF(0, 0, 0, 0);
    const QPointF first = node(0).toQPointF();
    QPolygonF points({first, first + QPointF(0.0001, 0.0001)}); // never empty
    for(const Node &n : nodes)
        points << n.toQPointF();
    for(int i = 0; i < load_n() && alsoLoads; i++)
        points << load(i).shape();
    return points.boundingRect();
}

double Structure::mMax() const
{
    double m = 0;
    foreach(Load l, loads)
    {
        if(l.isDouble() || l.typ() == Load::moment)
            m = qMax(m, fabs(l.M()));
    }
    if(isCalculated())
        m = qMax(m, globalMMax);
    return m;
}

// the biggest line load or the biggest force of the others
static double biggestLoad(const QList<Load> &loads, bool lineLoads)
{
    double p = 0;
    for(const Load &l : loads)
    {
        if(lineLoads ? l.isDistributed() : l.isDouble() || l.typ() == Load::nodeLoad)
            p = qMax(p, std::hypot(l.Px(), l.Pz()));
    }
    return p;
}

double Structure::pMax() const
{
    const double p = biggestLoad(loads, false);
    return isCalculated() ? qMax(p, globalPMax) : p;
}

double Structure::lineLoadMax() const
{
    return biggestLoad(loads, true);
}

double Structure::uMax() const
{
    double u = globalUMax;
    for(const Load &l : loads)
        if(l.typ() == Load::forcedDisplacement)
            u = qMax(u, std::hypot(l.Px(), l.Pz()));
    return u;
}

bool Structure::isSelectionEmpty() const
{
    const auto isSelected = [](const Element &e)
    { return e.isSelected(); };
    // a support can be selected alone in the tree
    const auto hasSelectedSupport = [](const Node &n)
    { return n.hasSupport() && n.support().isSelected(); };
    return std::none_of(nodes.begin(), nodes.end(), isSelected) &&
           std::none_of(nodes.begin(), nodes.end(), hasSelectedSupport) &&
           std::none_of(beams.begin(), beams.end(), isSelected) &&
           std::none_of(loads.begin(), loads.end(), isSelected);
}

void Structure::deleteSelection()
{
    if(isSelectionEmpty())
        return;
    beginS(tr("delete"));
    for(int i = load_n() - 1; i >= 0; i--)
        if(load(i).isSelected())
            removeLoad(i);
    for(int i = beam_n() - 1; i >= 0; i--)
        if(beam(i).isSelected())
            removeBeam(i);
    for(int i = node_n() - 1; i >= 0; i--)
    {
        if(node(i).isSelected())
            removeNode(i);
        else if(node(i).hasSupport() && node(i).support().isSelected()) // alone, only in the tree
            setSupport(i, Support());
    }
    endS();
}

// max is the biggest value that is drawn with this scale
void Structure::setScale(double *scale, const double &max, const double &s)
{
    if(!qIsFinite(s) || max * s > 5000)
        return;
    *scale = s;
    emit changedScale();
}

void Structure::calculateShapes() const
{
    Structure *t = const_cast<Structure *>(this);
    QMap<int, QLineF> line; // the next load on a beam is drawn on the last one
    for(int i = 0; i < load_n(); i++)
    {
        const Load &l = load(i);
        if(l.isDistributed())
        {
            const QPolygonF shape = l.outline(line.value(l.at(), beam(l.at()).toQLineF()), scaleLineLoad());
            line.insert(l.at(), QLineF(shape[1], shape[2]));
            t->loads[i].setShape(shape);
        }
        else if(l.typ() == Load::nodeLoad)
        {
            const QPointF p = node(l.at()).toQPointF();
            t->loads[i].setShape(QPolygonF({p, p - QPointF(l.Px(), l.Pz()) * scaleP()}));
        }
        else if(l.typ() == Load::forcedDisplacement)
        {
            const QPointF p = node(l.at()).toQPointF();
            t->loads[i].setShape(QPolygonF({p, p + QPointF(l.Px(), l.Pz()) * scaleU()}));
        }
        else // it can have been a force before
            t->loads[i].setShape(QPolygonF());
    }
}

void Structure::mergeWith(Structure *tw, QPointF dp)
{
    emit beginS(tr("paste"));
    QMap<int, int> n;
    int beamCount = beam_n();

    for(int i = 0; i < tw->node_n(); i++)
    {
        Node pasted = tw->node(i);
        pasted.setX(pasted.x() + dp.x());
        pasted.setZ(pasted.z() + dp.y());
        const int there = nearestNode(pasted.toQPointF(), 1e-6); // up to rounding errors
        if(there == -1)
            n.insert(i, addNode(pasted));
        else
        {
            if(pasted.hasSupport())
                setSupport(there, pasted.support());
            n.insert(i, there);
        }
    }

    for(int i = 0; i < tw->beam_n(); i++)
    {
        Beam b(tw->beam(i));
        b.setLeftNode(n.value(b.leftNodeI(), -1));
        b.setRightNode(n.value(b.rightNodeI(), -1));

        Q_ASSERT(tw->beam(i).leftNodeI() != -1);
        Q_ASSERT(tw->beam(i).rightNodeI() != -1);

        b.setParent(this);
        addBeam(b);
    }
    // load sets of the pasted structure, matched by name
    QMap<int, int> loadSetMap;
    for(int i = 0; i < tw->loadSet_n(); i++)
    {
        int j = getLoadSetIDbyName(tw->loadSet(i).name());
        if(j == -1)
            j = addLoadSet(tw->loadSet(i));
        loadSetMap.insert(i, j);
    }

    for(int i = 0; i < tw->load_n(); i++)
    {
        Load l = tw->load(i);
        l.setBeam(l.isOnBeam() ? l.at() + beamCount : n.value(l.at()));
        l.setSet(loadSetMap.value(l.set(), -1));
        addLoad(l);
    }

    emit endS();
}
