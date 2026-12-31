// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OBJECTLISTS_H
#define OBJECTLISTS_H

#include "colinicons.h"
#include "svgicons.h"
#include "loadvalue.h"
#include "structure.h"
#include "objectlist.h"
#include "unitsettings.h"

/* The objects of the structure, and a draft that is added as soon as it is complete.
 * A wrong input makes an object incomplete, this is never written. */
template <typename T>
class structureList : public objectList
{
public:
    structureList(Structure *tw, const T &empty, const QString &addIcon) :
        tw(tw), empty(empty), draft(empty), addIcon(addIcon) {}

    treeCell cell(int i, int part, int column) const final
    {
        if(i < count())
            return show(at(i), i, part, column);
        treeCell c;
        if(isNew(i)) // if not, an object was just removed and its row is the next
            c = show(draft, i, part, column);
        if(c.hint.isEmpty())
            c = treeCell();
        if(column == 0)
            c.icon = addIcon;
        return c;
    }

    void enter(int i, int part, int column, const QString &text) final
    {
        T o = isNew(i) ? draft : at(i);
        change(&o, part, column, text);
        if(isNew(i))
            draft = isComplete(o) ? empty : o;
        if(!isComplete(o))
            return;
        if(isNew(i))
            add(o);
        else
            edit(i, o);
    }

protected:
    virtual const T &at(int i) const = 0;
    virtual treeCell show(const T &o, int i, int part, int column) const = 0;
    virtual void change(T *o, int part, int column, const QString &text) const = 0;
    virtual bool isComplete(const T &o) const = 0;
    virtual void add(const T &o) = 0;
    virtual void edit(int i, const T &o) = 0;

    Structure *tw;

private:
    const T empty;
    T draft;
    const QString addIcon;
};

/**************************************
 *            CELLS                   *
 **************************************/

inline treeCell numberCell(const double &d, const QString &hint = QString())
{
    return {.text = qIsNaN(d) ? QString() : unitSettings::instance().shortText(d), .hint = hint, .editable = true};
}

inline double toNumber(const QString &text) // NaN after a wrong input
{
    bool ok;
    const double d = unitSettings::toNumber(text, &ok);
    return ok ? d : qQNaN();
}

inline treeCell indexCell(const int &i, const QString &hint)
{
    return {.text = i < 0 ? QString() : QString::number(i), .hint = hint, .editable = true};
}

inline int toIndex(const QString &text, const int &count) // -1 after a wrong input
{
    bool ok;
    const int i = text.toInt(&ok);
    return ok && i >= 0 && i < count ? i : -1;
}

inline treeCell springCell(const bool &locked, const double &c)
{
    const QString free = objectList::tr("free"), fixed = objectList::tr("locked");
    const QString text = locked ? fixed : (c == 0 ? free : "c = " + unitSettings::instance().shortText(c));
    QStringList choices = {free, fixed};
    if(!choices.contains(text))
        choices << text;
    return {.text = text, .editable = true, .choices = choices, .otherText = true};
}

inline double toSpring(const QString &text) // 0 for free and infinite for locked
{
    if(text == objectList::tr("free"))
        return 0;
    return text == objectList::tr("locked") ? qInf() : toNumber(QString(text).remove("c = "));
}

inline QStringList loadSetNames(const Structure *tw)
{
    QStringList names;
    for(int i = 0; i < tw->loadSet_n(); i++)
        names << tw->loadSet(i).name();
    return names;
}

/**************************************
 *            OBJECTS                 *
 **************************************/

class nodeList : public structureList<Node> // with its support
{
public:
    explicit nodeList(Structure *tw) :
        structureList(tw, Node(qQNaN(), qQNaN()), "node_plus") {}
    int partCount(int i) const override { return at(i).hasSupport(); }

    QString icon() const override { return colinIcons::icon(Colin::DrawNode); }
    QStringList titles() const override { return {tr("nodes"), "X[m]", "Z[m]", QString(QChar(0x03B1)) + "[°]"}; }
    int count() const override { return tw->node_n(); }

protected:
    const Node &at(int i) const override { return tw->node(i); }

    treeCell show(const Node &n, int, int part, int column) const override
    {
        if(part >= 0)
        {
            if(!n.hasSupport() || column > 3)
                return {};
            const Support &s = n.support();
            if(column == 0)
                return {.icon = colinIcons::icon(s.simpleform())};
            return springCell(s.fixed(column - 1), s.c(column - 1) * unitSettings::instance().spring(column - 1).factor);
        }
        switch(column)
        {
        case 0:
            return {.icon = colinIcons::icon(Colin::DrawNode)};
        case 1:
            return numberCell(n.x(), tr("x"));
        case 2:
            return numberCell(n.z(), tr("z"));
        case 3: // the angle belongs to the support
            return n.hasSupport() ? numberCell(-n.angle() * ANGLEPREFIX) : treeCell();
        default:
            return {};
        }
    }

    void change(Node *n, int part, int column, const QString &text) const override
    {
        if(part >= 0)
        {
            const double c = toSpring(text) / unitSettings::instance().spring(column - 1).factor;
            n->support_editable().setFixed(column - 1, qIsInf(c));
            if(!qIsInf(c))
                n->support_editable().setC(column - 1, c);
        }
        else if(column == 1)
            n->setX(toNumber(text));
        else if(column == 2)
            n->setZ(toNumber(text));
        else
            n->support_editable().setAngle(-toNumber(text) / ANGLEPREFIX);
    }

    bool isComplete(const Node &n) const override
    {
        const Support s = n.hasSupport() ? n.support() : Support();
        return qIsFinite(n.x() + n.z() + s.angle() + s.c(0) + s.c(1) + s.c(2));
    }

    void add(const Node &n) override { tw->addNode(n); }
    void edit(int i, const Node &n) override
    {
        if(n.hasSupport() && n.support() != at(i).support())
            tw->setSupport(i, n.support()); // also its forced displacements
        else
            tw->editNode(i, n);
    }
};

class beamList : public structureList<Beam> // with its hinges
{
public:
    explicit beamList(Structure *tw) :
        structureList(tw, Beam(tw, -1, -1, 0, 0), "beam_plus") {}
    int partCount(int) const override { return 6; }

    QString icon() const override { return colinIcons::icon(Colin::DrawBeam); }
    QStringList titles() const override { return {tr("beams"), tr("left node"), tr("right node"), tr("material"), tr("cross section")}; }
    int count() const override { return tw->beam_n(); }

protected:
    const Beam &at(int i) const override { return tw->beam(i); }

    treeCell show(const Beam &b, int, int part, int column) const override
    {
        if(part >= 0)
        {
            const Colin::Action hinges[] = {Colin::DrawJointN, Colin::DrawJointQ, Colin::DrawJointM};
            if(column == 0)
                return {.text = tr("hinge") + " " + QString::number(part),
                        .icon = b.hasSpring(part) ? "spring" : (b.joint(part) ? colinIcons::icon(hinges[part % 3]) : QString())};
            return column == 1 ? springCell(!b.joint(part), b.spring(part) * unitSettings::instance().spring(part).factor) : treeCell();
        }
        switch(column)
        {
        case 0:
            return {.icon = colinIcons::icon(Colin::DrawBeam)};
        case 1:
            return indexCell(b.leftNodeI(), tr("from"));
        case 2:
            return indexCell(b.rightNodeI(), tr("to"));
        case 3:
            return {.text = b.material().name(), .editable = true, .choices = LIB.materialNames()};
        case 4:
            return {.text = b.crossSection().name(), .editable = true, .choices = LIB.crossSectionNames()};
        default:
            return {};
        }
    }

    void change(Beam *b, int part, int column, const QString &text) const override
    {
        const int node = toIndex(text, tw->node_n());
        if(part >= 0)
        {
            const double c = toSpring(text) / unitSettings::instance().spring(part).factor;
            b->setJoint(part, !qIsInf(c));
            if(!qIsInf(c))
                b->setSpring(part, c);
        }
        else if(column == 1)
            b->setLeftNode(node == b->rightNodeI() ? -1 : node);
        else if(column == 2)
            b->setRightNode(node == b->leftNodeI() ? -1 : node);
        else if(column == 3)
            b->setMaterial(LIB.IndexFromMaterialByName(text));
        else
            b->setCrossSection(LIB.IndexFromCrossSectionByName(text));
    }

    bool isComplete(const Beam &b) const override
    {
        double springs = 0;
        for(int j = 0; j < 6; j++)
            springs += b.spring(j);
        return qMin(b.leftNodeI(), b.rightNodeI()) >= 0 && qMax(b.leftNodeI(), b.rightNodeI()) < tw->node_n() &&
               b.materialI() >= 0 && b.crossSectionI() >= 0 && qIsFinite(springs);
    }

    void add(const Beam &b) override { tw->addBeam(Beam(tw, b.leftNodeI(), b.rightNodeI(), LIB.currentMaterial(), LIB.currentCrossSection())); }
    void edit(int i, const Beam &b) override { tw->editBeam(i, b); }
};

/* Loads, temperatures and displacements have their own lists. Each list has a row
 * for every load, so that all have the same numbers, but only shows its types. */
class loadList : public structureList<Load>
{
public:
    loadList(Structure *tw, const QList<Load::form> &types, const QString &place, const QString &addIcon) :
        structureList(tw, Load(Load::form(-1), -1, 0, 0, 0), addIcon), types(types), place(place) {}
    bool isShown(int i) const override { return i >= count() || types.contains(at(i).typ()); }
    int count() const override { return tw->load_n(); }

protected:
    const Load &at(int i) const override { return tw->load(i); }

    static bool hasTyp(const Load &l) { return int(l.typ()) >= 0; }
    static QString typIcon(const QString &name) { return colinIcons::icon(Load::form(loadNames().indexOf(name))); }
    int setColumn() const { return types.contains(Load::tempChange) ? 4 : 5; } // temperatures have two values, the others three

    treeCell show(const Load &l, int, int, int column) const override
    {
        if(column == 0)
        {
            const QString name = loadNames().value(int(l.typ()));
            QStringList names;
            for(const Load::form &typ : types)
                names << loadNames().at(int(typ));
            return {.text = name, .icon = hasTyp(l) ? typIcon(name) : QString(), .hint = tr("type"), .editable = true, .choices = names, .choiceIcon = typIcon};
        }
        if(column == 1)
        {
            treeCell c = indexCell(l.at(), place);
            if(hasTyp(l))
                c.icon = colinIcons::icon(l.isOnBeam() ? Colin::DrawBeam : Colin::DrawNode);
            return c;
        }
        if(column > setColumn())
            return {};
        if(column == setColumn())
        {
            const LoadSet none(tr("none")), &set = l.set() < 0 ? none : tw->loadSet(l.set());
            return {.text = set.name(), .icon = l.set() < 0 ? QString() : svgIcons::colorIcon(set.color()), .editable = true, .choices = QStringList(none.name()) + loadSetNames(tw)};
        }
        const Load::component c = Load::component(column - 2);
        return l.has(c) ? numberCell(l.value(c) * loadValue(l, c).unit.factor) : treeCell{.text = "-"};
    }

    void change(Load *l, int, int column, const QString &text) const override
    {
        const Load::component c = Load::component(column - 2);
        if(column == 0)
            l->changeTyp(Load::form(loadNames().indexOf(text)));
        else if(column == setColumn())
            l->setSet(tw->getLoadSetIDbyName(text));
        else if(column > 1)
            l->setValue(c, toNumber(text) / loadValue(*l, c).unit.factor);

        // there have to be enough nodes or beams, a new load can get its number before its type
        const int places = hasTyp(*l) ? tw->placeCount(*l) : qMax(tw->node_n(), tw->beam_n());
        const int at = column == 1 ? toIndex(text, places) : l->at();
        l->setBeam(at < places ? at : -1);
    }

    bool isComplete(const Load &l) const override { return hasTyp(l) && l.at() >= 0 && qIsFinite(l.Px() + l.Pz() + l.M()); }

    void add(const Load &l) override { tw->addLoad(Load(l.typ(), l.at(), 0, 0, 0, tw->currentLoadSet())); }
    void edit(int i, const Load &l) override
    {
        if(l.set() != at(i).set())
            tw->setLoadSet(i, l.set()); // needs no hinges or supports
        else
            tw->changeLoad(i, l);
    }

private:
    const QList<Load::form> types;
    const QString place;
};

class forceList : public loadList
{
public:
    explicit forceList(Structure *tw) :
        loadList(tw, {Load::nodeLoad, Load::moment, Load::uniformlyDistibutedLoad, Load::increasingLinearLoad, Load::decreasingLinearLoad, Load::doubleLoadLeft, Load::doubleLoadRight, Load::doubleMomentLeft, Load::doubleMomentRight},
                 tr("node or beam"), "load_plus") {}
    QString icon() const override { return colinIcons::icon(Load::nodeLoad); }
    QStringList titles() const override
    {
        const unitSettings &units = unitSettings::instance();
        return {tr("loads"), tr("position"), QString("Px[%1]/[%1/m]").arg(units.force().name), QString("Pz[%1]/[%1/m]").arg(units.force().name),
                QString("M[%1]").arg(units.moment().name), tr("load set")};
    }
};

class temperatureList : public loadList
{
public:
    explicit temperatureList(Structure *tw) :
        loadList(tw, {Load::tempChange, Load::tempDiffrence}, tr("beam"), "temp_plus") {}
    QString icon() const override { return colinIcons::icon(Colin::DrawTemp); }
    QStringList titles() const override { return {tr("temperatures"), tr("beam"), QString(QChar(0x0394)) + "T[K]", "dT/dz[K/m]", tr("load set")}; }
};

class displacementList : public loadList
{
public:
    explicit displacementList(Structure *tw) :
        loadList(tw, {Load::forcedDisplacement, Load::forcedRotation}, tr("node"), "displacement_plus") {}
    QString icon() const override { return colinIcons::icon(Load::forcedDisplacement); }
    QStringList titles() const override
    {
        const unitSettings &units = unitSettings::instance();
        return {tr("displacements"), tr("node"), QString("ux[%1]").arg(units.displacement().name), QString("uz[%1]").arg(units.displacement().name),
                QString(QChar(0x03C6)) + "[" + units.rotation().name + "]", tr("load set")};
    }
};

class loadSetList : public structureList<LoadSet>
{
public:
    explicit loadSetList(Structure *tw) :
        structureList(tw, LoadSet(), "bls_plus") {}

    QString icon() const override { return colinIcons::setsIcon(false); }
    QStringList titles() const override { return {tr("load sets"), tr("name"), tr("color")}; }
    int count() const override { return tw->loadSet_n(); }

protected:
    const LoadSet &at(int i) const override { return tw->loadSet(i); }

    treeCell show(const LoadSet &s, int i, int, int column) const override
    {
        switch(column)
        {
        case 0:
            return {.icon = colinIcons::setsIcon(false)};
        case 1:
            return {.text = s.name(), .hint = tr("add load set"), .editable = true, .bold = i == tw->currentLoadSet()}; // new loads get this set
        case 2:
            return {.text = s.color().name(), .icon = svgIcons::colorIcon(s.color())};
        default:
            return {};
        }
    }

    void change(LoadSet *s, int, int, const QString &text) const override { s->setName(text.trimmed()); }
    bool isComplete(const LoadSet &s) const override { return !s.name().isEmpty(); }
    void add(const LoadSet &s) override { tw->addLoadSet(s); }
    void edit(int i, const LoadSet &s) override { tw->setLoadSetName(i, s.name()); }
};

class combinationList : public structureList<Combination> // with its load sets, the last row adds one
{
public:
    explicit combinationList(Structure *tw) :
        structureList(tw, Combination(), "cls_plus") {}
    int partCount(int i) const override { return at(i).count() + 1; }
    bool isOpen() const override { return true; }
    void check(int i, bool on) override { tw->setActiveCombination(i, on); }

    QString icon() const override { return colinIcons::setsIcon(true); }
    QStringList titles() const override { return {tr("combinations"), tr("name"), tr("active")}; }
    int count() const override { return tw->combination_n(); }

protected:
    const Combination &at(int i) const override { return tw->combination(i); }

    treeCell show(const Combination &c, int i, int part, int column) const override
    {
        if(part >= 0)
        {
            if(part > c.count() || column > 2)
                return {};
            const bool isNewPart = part == c.count();
            if(column == 0)
                return {.icon = isNewPart ? colinIcons::setsIcon(false, true) : QString()};
            if(column == 2)
                return isNewPart ? treeCell{.hint = tr("factor")} : numberCell(c.fac(part));
            treeCell set = {.hint = tr("add load set"), .editable = true, .choices = loadSetNames(tw) << LoadSet::gravitySet().name()};
            if(!isNewPart)
            {
                set.text = tw->loadSet(c.loadSet(part)).name();
                set.icon = svgIcons::colorIcon(tw->loadSet(c.loadSet(part)).color());
            }
            return set;
        }
        switch(column)
        {
        case 0:
            return {.icon = colinIcons::setsIcon(true)};
        case 1:
            return {.text = c.name(), .hint = tr("add combination"), .editable = true};
        case 2:
            return isNew(i) ? treeCell() : treeCell{.checked = tw->isActiveCombination(i)}; // its results are shown
        default:
            return {};
        }
    }

    void change(Combination *c, int part, int column, const QString &text) const override
    {
        if(part < 0)
            c->setName(text.trimmed());
        else if(part == c->count())
            c->addLoadSet(tw->getCombinedSetByName(text), 1);
        else if(column == 1)
            c->setLoadSet(part, tw->getCombinedSetByName(text));
        else
            c->setFac(part, toNumber(text));
    }

    bool isComplete(const Combination &c) const override
    {
        double factors = 0;
        for(int i = 0; i < c.count(); i++)
            factors += c.fac(i);
        return !c.name().isEmpty() && !c.contains(-1) && qIsFinite(factors);
    }

    void add(const Combination &c) override { tw->addCombination(c); }
    void edit(int i, const Combination &c) override { tw->editCombination(i, c); }
};

#endif // OBJECTLISTS_H
