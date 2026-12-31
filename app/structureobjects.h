// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STRUCTUREOBJECTS_H
#define STRUCTUREOBJECTS_H

#include "colinfile.h"
#include "colinicons.h"
#include "svgicons.h"
#include "library.h"
#include "unitsettings.h"

struct unitForQml
{
    Q_GADGET
    QML_FOREIGN(Unit)
    QML_VALUE_TYPE(unit)
};

/* An object of the structure for a menu in QML: its values and what can be done with it. The
 * values are read again when the number is set, and after each change that is made here */
class structureObject : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(StructureObject)
    QML_UNCREATABLE("")
    Q_PROPERTY(colinFile *file MEMBER file REQUIRED)
    Q_PROPERTY(int number READ number WRITE setNumber NOTIFY changed) // -1 is none
public:
    int number() const { return i; }
    void setNumber(int number)
    {
        i = number;
        emit changed();
    }

signals:
    void changed();

protected:
    Structure *tw() const { return file->structure(); }
    bool exists() const { return i >= 0; }

    colinFile *file = nullptr;
    int i = -1;
};

class nodeObject : public structureObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(NodeObject)
    Q_PROPERTY(double x READ x WRITE setX NOTIFY changed)
    Q_PROPERTY(double z READ z WRITE setZ NOTIFY changed)
    Q_PROPERTY(double angle READ angle WRITE setAngle NOTIFY changed) // NaN without a support
    Q_PROPERTY(Unit meter READ meter CONSTANT)
    Q_PROPERTY(Unit degree READ degree CONSTANT)
    Q_PROPERTY(QList<bool> locked READ locked NOTIFY changed)    // x, z and phi
    Q_PROPERTY(QVariantList springs READ springs NOTIFY changed) // maps with value and unit, NaN without one
public:
    double x() const { return node().x(); }
    double z() const { return node().z(); }
    double angle() const { return node().hasSupport() ? -node().angle() : qQNaN(); }
    void setX(double x);
    void setZ(double z);
    void setAngle(double angle);
    static Unit meter() { return {"m"}; }
    static Unit degree() { return {QChar(0x00B0), ANGLEPREFIX}; }
    QList<bool> locked() const;
    QVariantList springs() const;

    Q_INVOKABLE void toggleLock(int direction);
    Q_INVOKABLE void setSpring(int direction, double c); // NaN for none
    Q_INVOKABLE void copy();
    Q_INVOKABLE void cut();
    Q_INVOKABLE void remove() { tw()->removeNode(i); }

private:
    Node node() const { return exists() ? tw()->node(i) : Node(); }
    Support support() const { return node().hasSupport() ? node().support() : Support(); }
};

class beamObject : public structureObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(BeamObject)
    Q_PROPERTY(int crossSection READ crossSection WRITE setCrossSection NOTIFY changed)
    Q_PROPERTY(int material READ material WRITE setMaterial NOTIFY changed)
    Q_PROPERTY(QStringList crossSections READ crossSections NOTIFY changed)
    Q_PROPERTY(QStringList materials READ materials NOTIFY changed)
    Q_PROPERTY(QList<bool> hinges READ hinges NOTIFY changed)    // N, Q and M on the left, then on the right
    Q_PROPERTY(QVariantList springs READ springs NOTIFY changed) // of the hinges, maps with value and unit
public:
    int crossSection() const { return exists() ? tw()->beam(i).crossSectionI() : -1; }
    int material() const { return exists() ? tw()->beam(i).materialI() : -1; }
    void setCrossSection(int crossSection);
    void setMaterial(int material);
    static QStringList crossSections() { return LIB.crossSectionNames(); }
    static QStringList materials() { return LIB.materialNames(); }
    QList<bool> hinges() const;
    QVariantList springs() const;

    Q_INVOKABLE void toggleHinge(int j);
    Q_INVOKABLE void setSpring(int j, double c);
    Q_INVOKABLE void copy();
    Q_INVOKABLE void cut();
    Q_INVOKABLE void remove() { tw()->removeBeam(i); }
};

class loadObject : public structureObject // also a temperature or a displacement
{
    Q_OBJECT
    QML_NAMED_ELEMENT(LoadObject)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString icon READ icon NOTIFY changed)
    Q_PROPERTY(QVariantList values READ values NOTIFY changed) // maps with name, value, unit and component
    Q_PROPERTY(int type READ type WRITE setType NOTIFY changed)
    Q_PROPERTY(QVariantList types READ types NOTIFY changed) // it can be changed to, maps with type and icon
    Q_PROPERTY(bool isDouble READ isDouble NOTIFY changed)
    Q_PROPERTY(bool isDistributed READ isDistributed NOTIFY changed)
    Q_PROPERTY(bool isTemperature READ isTemperature NOTIFY changed)
    Q_PROPERTY(int loadSet READ loadSet NOTIFY changed)            // -1 for none
    Q_PROPERTY(QVariantList loadSets READ loadSets NOTIFY changed) // maps with name, icon and number
public:
    QString title() const;
    QString icon() const { return colinIcons::icon(load().typ()); }
    QVariantList values() const;
    int type() const { return int(load().typ()); }
    void setType(int type);
    QVariantList types() const;
    bool isDouble() const { return load().isDouble(); }
    bool isDistributed() const { return load().isDistributed(); }
    bool isTemperature() const { return load().isTemperature(); }
    int loadSet() const { return load().set(); }
    QVariantList loadSets() const;

    Q_INVOKABLE void setValue(int component, double value);
    Q_INVOKABLE void moveTo(int loadSet); // with all selected loads, if this one is selected
    Q_INVOKABLE void moveToNew();
    Q_INVOKABLE void copy();
    Q_INVOKABLE void cut();
    Q_INVOKABLE void remove() { tw()->removeLoad(i); }

private:
    Load load() const { return exists() ? tw()->load(i) : Load(Load::nodeLoad, -1, 0, 0, 0); }
};

class loadSetObject : public structureObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(LoadSetObject)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QColor color READ color WRITE setColor NOTIFY changed)
    Q_PROPERTY(bool isCurrent READ isCurrent NOTIFY changed) // used for new loads
public:
    QString name() const { return set().name(); }
    QColor color() const { return set().color(); }
    void setColor(const QColor &color);
    bool isCurrent() const { return exists() && i == tw()->currentLoadSet(); }

    Q_INVOKABLE void makeCurrent() { tw()->setCurrentLoadSet(i); }
    Q_INVOKABLE void remove() { tw()->removeLoadSet(i); }

private:
    LoadSet set() const { return exists() ? tw()->loadSet(i) : LoadSet(); }
};

class combinationObject : public structureObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CombinationObject)
    Q_PROPERTY(bool isActive READ isActive NOTIFY changed)
    Q_PROPERTY(int count READ count NOTIFY changed)                          // of its load sets
    Q_PROPERTY(QVariantList otherLoadSets READ otherLoadSets NOTIFY changed) // not in it, maps with name, icon and number
public:
    bool isActive() const { return exists() && tw()->isActiveCombination(i); }
    int count() const { return exists() ? tw()->combination(i).count() : 0; }
    QVariantList otherLoadSets() const;

    Q_INVOKABLE void toggle() { file->toggleCombination(i); }
    Q_INVOKABLE void addLoadSet(int set) { tw()->addLoadSetToCombination(i, set, 1); }
    Q_INVOKABLE void removeLoadSet(int part) { tw()->removeLoadSetFromCombination(i, part); }
    Q_INVOKABLE void remove() { tw()->removeCombination(i); }
};

#endif // STRUCTUREOBJECTS_H
