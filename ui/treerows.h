// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TREEROWS_H
#define TREEROWS_H

#include <QCoreApplication>
#include <QTreeWidget>
#include <optional>

#include "colinicons.h"
#include "loadsetmenu.h"
#include "loadvalue.h"
#include "structure.h"
#include "unitsettings.h"

struct treeCell
{
    QString text = {};
    QIcon icon = {};
    QString hint = {}; // what to enter if there is no text
    bool editable = false;
    QStringList choices = {}; // for a combo box
    bool otherText = false;   // than the choices
    QIcon (*choiceIcon)(const QString &) = nullptr;
    bool bold = false;
    std::optional<bool> checked = {};
};

/* A row has no copy of the data. The rows of the objects (objectRow) read and
 * write the structure, a row below them (support, hinge, ...) asks its parent. */
class treeRow : public QTreeWidgetItem
{
    Q_DECLARE_TR_FUNCTIONS(treeRow)
public:
    explicit treeRow(Structure *tw) :
        tw(tw)
    {
        setFlags(flags() | Qt::ItemIsEditable);
    }

    treeCell cell(int column) const { return isPart() ? object()->cell(number(), column) : cell(-1, column); }
    // the last row of a list adds a new object
    bool isNew() const { return !isPart() && number() == parent()->childCount() - 1; }
    virtual int partCount() const { return 0; }
    virtual bool isShown() const { return true; }

    QVariant data(int column, int role) const override
    {
        switch(role)
        {
        case Qt::DisplayRole:
        {
            const treeCell c = cell(column);
            if(column == 0 && !isPart() && !isNew())
                return QString("#%1 %2").arg(number()).arg(c.text).trimmed();
            return c.text.isEmpty() ? c.hint : c.text;
        }
        case Qt::EditRole:
            return cell(column).text;
        case Qt::DecorationRole:
        {
            const QIcon icon = cell(column).icon;
            return icon.isNull() ? QVariant() : icon;
        }
        case Qt::ForegroundRole:
        {
            const treeCell c = cell(column);
            const bool isHint = c.text.isEmpty() && !c.hint.isEmpty();
            return isHint ? treeWidget()->palette().brush(QPalette::Disabled, QPalette::Text) : QVariant();
        }
        case Qt::FontRole:
        {
            QFont f(treeWidget()->font());
            f.setBold(cell(column).bold);
            return f;
        }
        case Qt::CheckStateRole:
        {
            const std::optional<bool> checked = cell(column).checked;
            return checked ? QVariant(*checked ? Qt::Checked : Qt::Unchecked) : QVariant();
        }
        default:
            return QTreeWidgetItem::data(column, role);
        }
    }

    void setData(int column, int role, const QVariant &value) override
    {
        QWidget *view = treeWidget()->viewport();
        if(role == Qt::CheckStateRole)
            check(value == Qt::Checked);
        else if(value != cell(column).text)
            object()->enter(isPart() ? number() : -1, column, value.toString()); // can delete this row
        view->update();                                                          // the old value after a wrong input
    }

protected:
    int number() const { return parent()->indexOfChild(const_cast<treeRow *>(this)); }

    // part is the number of the row below the object, -1 for the object itself
    virtual treeCell cell(int, int) const { return {}; }
    virtual void enter(int, int, const QString &) {}
    virtual void check(bool) {}

    Structure *tw;

private:
    bool isPart() const { return parent()->parent(); }
    treeRow *object() const { return static_cast<treeRow *>(isPart() ? parent() : const_cast<treeRow *>(this)); }
};

/* The row of an object, or of a draft that is added as soon as it is complete.
 * A wrong input makes an object incomplete, this is never written. */
template <typename T>
class objectRow : public treeRow
{
public:
    objectRow(Structure *tw, const T &empty, const QString &addIcon) :
        treeRow(tw), empty(empty), draft(empty), addIcon(colinIcons::svgIcon(addIcon)) {}

protected:
    virtual int count() const = 0;
    virtual const T &at(int i) const = 0;
    virtual treeCell show(const T &o, int part, int column) const = 0;
    virtual void change(T *o, int part, int column, const QString &text) const = 0;
    virtual bool isComplete(const T &o) const = 0;
    virtual void add(const T &o) = 0;
    virtual void edit(int i, const T &o) = 0;

    treeCell cell(int part, int column) const override
    {
        const int i = number();
        if(i < count())
            return show(at(i), part, column);
        treeCell c;
        if(i == count()) // if not, an object was just removed and its row is the next
            c = show(draft, part, column);
        if(c.hint.isEmpty())
            c = treeCell();
        if(column == 0)
            c.icon = addIcon;
        return c;
    }

    void enter(int part, int column, const QString &text) override
    {
        const int i = number();
        T o = isNew() ? draft : at(i);
        change(&o, part, column, text);
        if(isNew())
            draft = isComplete(o) ? empty : o;
        if(!isComplete(o))
            return;
        if(isNew())
            add(o);
        else
            edit(i, o);
    }

private:
    const T empty;
    T draft;
    QIcon addIcon;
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
    const QString free = treeRow::tr("free"), fixed = treeRow::tr("locked");
    const QString text = locked ? fixed : (c == 0 ? free : "c = " + unitSettings::instance().shortText(c));
    QStringList choices = {free, fixed};
    if(!choices.contains(text))
        choices << text;
    return {.text = text, .editable = true, .choices = choices, .otherText = true};
}

inline double toSpring(const QString &text) // 0 for free and infinite for locked
{
    if(text == treeRow::tr("free"))
        return 0;
    return text == treeRow::tr("locked") ? qInf() : toNumber(QString(text).remove("c = "));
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

class nodeRow : public objectRow<Node> // with its support
{
public:
    explicit nodeRow(Structure *tw) :
        objectRow(tw, Node(qQNaN(), qQNaN()), "node_plus") {}
    int partCount() const override { return !isNew() && at(number()).hasSupport(); }

protected:
    int count() const override { return tw->node_n(); }
    const Node &at(int i) const override { return tw->node(i); }

    treeCell show(const Node &n, int part, int column) const override
    {
        const colinIcons &icons = colinIcons::instance();
        if(part >= 0)
        {
            if(!n.hasSupport() || column > 3)
                return {};
            const Support &s = n.support();
            if(column == 0)
                return {.icon = icons.icon(s.simpleform())};
            return springCell(s.fixed(column - 1), s.c(column - 1) * unitSettings::instance().springFactor(column - 1));
        }
        switch(column)
        {
        case 0:
            return {.icon = icons.icon(Colin::drawNode)};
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
            const double c = toSpring(text) / unitSettings::instance().springFactor(column - 1);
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

class beamRow : public objectRow<Beam> // with its hinges
{
public:
    explicit beamRow(Structure *tw) :
        objectRow(tw, Beam(tw, -1, -1, 0, 0), "beam_plus") {}
    int partCount() const override { return isNew() ? 0 : 6; }

protected:
    int count() const override { return tw->beam_n(); }
    const Beam &at(int i) const override { return tw->beam(i); }

    treeCell show(const Beam &b, int part, int column) const override
    {
        const colinIcons &icons = colinIcons::instance();
        if(part >= 0)
        {
            const Colin::Action hinges[] = {Colin::drawJointN, Colin::drawJointQ, Colin::drawJointM};
            if(column == 0)
                return {.text = tr("hinge") + " " + QString::number(part),
                        .icon = b.hasSpring(part) ? svgIcons::svgIcon("spring") : (b.joint(part) ? icons.icon(hinges[part % 3]) : QIcon())};
            return column == 1 ? springCell(!b.joint(part), b.spring(part) * unitSettings::instance().springFactor(part)) : treeCell();
        }
        switch(column)
        {
        case 0:
            return {.icon = icons.icon(Colin::drawBeam)};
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
            const double c = toSpring(text) / unitSettings::instance().springFactor(part);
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
class loadRow : public objectRow<Load>
{
public:
    loadRow(Structure *tw, const QList<Load::form> &types, const QString &place, const QString &addIcon) :
        objectRow(tw, Load(Load::form(-1), -1, 0, 0, 0), addIcon), types(types), place(place) {}
    bool isShown() const override { return isNew() || types.contains(at(number()).typ()); }

protected:
    int count() const override { return tw->load_n(); }
    const Load &at(int i) const override { return tw->load(i); }

    static bool hasTyp(const Load &l) { return int(l.typ()) >= 0; }
    static QIcon typIcon(const QString &name) { return colinIcons::instance().icon(Load::form(loadNames().indexOf(name))); }
    int setColumn() const { return types.contains(Load::tempChange) ? 4 : 5; } // temperatures have two values, the others three

    treeCell show(const Load &l, int, int column) const override
    {
        if(column == 0)
        {
            const QString name = loadNames().value(int(l.typ()));
            QStringList names;
            for(const Load::form &typ : types)
                names << loadNames().at(int(typ));
            return {.text = name, .icon = hasTyp(l) ? typIcon(name) : QIcon(), .hint = tr("type"), .editable = true, .choices = names, .choiceIcon = typIcon};
        }
        if(column == 1)
        {
            treeCell c = indexCell(l.at(), place);
            if(hasTyp(l))
                c.icon = colinIcons::instance().icon(l.isOnBeam() ? Colin::drawBeam : Colin::drawNode);
            return c;
        }
        if(column > setColumn())
            return {};
        if(column == setColumn())
        {
            const LoadSet none(tr("none")), &set = l.set() < 0 ? none : tw->loadSet(l.set());
            return {.text = set.name(), .icon = l.set() < 0 ? QIcon() : loadSetMenu::icon(set.color()), .editable = true, .choices = QStringList(none.name()) + loadSetNames(tw)};
        }
        const Load::component c = Load::component(column - 2);
        return l.has(c) ? numberCell(l.value(c) * loadValue(l, c).factor) : treeCell{.text = "-"};
    }

    void change(Load *l, int, int column, const QString &text) const override
    {
        const Load::component c = Load::component(column - 2);
        if(column == 0)
            l->changeTyp(Load::form(loadNames().indexOf(text)));
        else if(column == setColumn())
            l->setSet(tw->getLoadSetIDbyName(text));
        else if(column > 1)
            l->setValue(c, toNumber(text) / loadValue(*l, c).factor);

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

class forceRow : public loadRow
{
public:
    explicit forceRow(Structure *tw) :
        loadRow(tw, {Load::nodeLoad, Load::moment, Load::uniformlyDistibutedLoad, Load::increasingLinearLoad, Load::decreasingLinearLoad, Load::doubleLoadLeft, Load::doubleLoadRight, Load::doubleMomentLeft, Load::doubleMomentRight},
                tr("node or beam"), "load_plus") {}
};

class temperatureRow : public loadRow
{
public:
    explicit temperatureRow(Structure *tw) :
        loadRow(tw, {Load::tempChange, Load::tempDiffrence}, tr("beam"), "temp_plus") {}
};

class displacementRow : public loadRow
{
public:
    explicit displacementRow(Structure *tw) :
        loadRow(tw, {Load::forcedDisplacement, Load::forcedRotation}, tr("node"), "displacement_plus") {}
};

class loadSetRow : public objectRow<LoadSet>
{
public:
    explicit loadSetRow(Structure *tw) :
        objectRow(tw, LoadSet(), "bls_plus") {}

protected:
    int count() const override { return tw->loadSet_n(); }
    const LoadSet &at(int i) const override { return tw->loadSet(i); }

    treeCell show(const LoadSet &s, int, int column) const override
    {
        switch(column)
        {
        case 0:
            return {.icon = loadSetMenu::setsIcon(false)};
        case 1:
            return {.text = s.name(), .hint = tr("add load set"), .editable = true, .bold = number() == tw->currentLoadSet()}; // new loads get this set
        case 2:
            return {.text = s.color().name(), .icon = loadSetMenu::icon(s.color())};
        default:
            return {};
        }
    }

    void change(LoadSet *s, int, int, const QString &text) const override { s->setName(text.trimmed()); }
    bool isComplete(const LoadSet &s) const override { return !s.name().isEmpty(); }
    void add(const LoadSet &s) override { tw->addLoadSet(s); }
    void edit(int i, const LoadSet &s) override { tw->setLoadSetName(i, s.name()); }
};

class combinationRow : public objectRow<Combination> // with its load sets, the last row adds one
{
public:
    explicit combinationRow(Structure *tw) :
        objectRow(tw, Combination(), "cls_plus") {}
    int partCount() const override { return isNew() ? 0 : at(number()).count() + 1; }

protected:
    int count() const override { return tw->combination_n(); }
    const Combination &at(int i) const override { return tw->combination(i); }

    treeCell show(const Combination &c, int part, int column) const override
    {
        if(part >= 0)
        {
            if(part > c.count() || column > 2)
                return {};
            const bool isNewPart = part == c.count();
            if(column == 0)
                return {.icon = isNewPart ? loadSetMenu::setsIcon(false, true) : QIcon()};
            if(column == 2)
                return isNewPart ? treeCell{.hint = tr("factor")} : numberCell(c.fac(part));
            treeCell set = {.hint = tr("add load set"), .editable = true, .choices = loadSetNames(tw) << LoadSet::gravitySet().name()};
            if(!isNewPart)
            {
                set.text = tw->loadSet(c.loadSet(part)).name();
                set.icon = loadSetMenu::icon(tw->loadSet(c.loadSet(part)).color());
            }
            return set;
        }
        switch(column)
        {
        case 0:
            return {.icon = loadSetMenu::setsIcon(true)};
        case 1:
            return {.text = c.name(), .hint = tr("add combination"), .editable = true};
        case 2:
            return isNew() ? treeCell() : treeCell{.checked = tw->isActiveCombination(number())}; // its results are shown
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
    void check(bool on) override { tw->setActiveCombination(number(), on); }
};

#endif // TREEROWS_H
