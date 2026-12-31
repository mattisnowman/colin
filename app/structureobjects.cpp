// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "structureobjects.h"

#include <numeric>

#include "clipboard.h"
#include "loadvalue.h"
#include "xmlwriter.h"

static QVariantMap spring(int direction, double c)
{
    return {{"value", c != 0 ? c : qQNaN()}, {"unit", QVariant::fromValue(unitSettings::instance().spring(direction))}};
}

static QVariantMap entryOf(const Structure *tw, int loadSet)
{
    const LoadSet &set = tw->loadSet(loadSet);
    return {{"name", set.name()}, {"icon", svgIcons::colorIcon(set.color())}, {"number", loadSet}};
}

void nodeObject::setX(double x)
{
    tw()->setX(i, x);
    emit changed();
}

void nodeObject::setZ(double z)
{
    tw()->setZ(i, z);
    emit changed();
}

void nodeObject::setAngle(double angle)
{
    tw()->setAngle(i, -angle);
    emit changed();
}

QList<bool> nodeObject::locked() const
{
    const Support s = support();
    return {s.x(), s.z(), s.phi()};
}

QVariantList nodeObject::springs() const
{
    const Support s = support();
    return {spring(0, s.c_x()), spring(1, s.c_z()), spring(2, s.c_phi())};
}

void nodeObject::toggleLock(int direction)
{
    Support s = support(); // keep the other springs and the angle
    s.setFixed(direction, !s.fixed(direction));
    tw()->setSupport(i, s);
    emit changed();
}

void nodeObject::setSpring(int direction, double c)
{
    Support s = support();
    s.setC(direction, qIsNaN(c) ? 0 : c);
    tw()->setSupport(i, s);
    emit changed();
}

void nodeObject::copy()
{
    tw()->deselectAll();
    tw()->selectNode(i, true);
    clipboard::copy(*tw());
}

void nodeObject::cut()
{
    copy();
    tw()->deleteSelection();
}

void beamObject::setCrossSection(int crossSection)
{
    tw()->setCrossSection(i, crossSection);
    emit changed();
}

void beamObject::setMaterial(int material)
{
    tw()->setMaterial(i, material);
    emit changed();
}

QList<bool> beamObject::hinges() const
{
    QList<bool> all(6, false);
    if(exists())
        for(int j = 0; j < 6; j++)
            all[j] = tw()->beam(i).joint(j);
    return all;
}

QVariantList beamObject::springs() const
{
    QVariantList all;
    for(int j = 0; j < 6; j++)
        all.append(spring(j, exists() ? tw()->beam(i).spring(j) : 0));
    return all;
}

void beamObject::toggleHinge(int j)
{
    tw()->setJoint(i, j, !tw()->beam(i).joint(j));
    emit changed();
}

void beamObject::setSpring(int j, double c)
{
    tw()->setSpring(i, j, qIsNaN(c) ? 0 : c);
    emit changed();
}

void beamObject::copy()
{
    tw()->deselectAll();
    tw()->selectBeam(i, true);
    clipboard::copy(*tw());
}

void beamObject::cut()
{
    copy();
    tw()->deleteSelection();
}

QString loadObject::title() const
{
    const Load l = load();
    QString title = tr("load #%1");
    if(l.typ() == Load::moment)
        title = tr("moment #%1");
    else if(l.isDouble())
        title = l.has(Load::Phi) ? tr("double moment #%1") : tr("double force #%1");
    else if(l.isDisplacement())
        title = l.has(Load::Phi) ? tr("forced rotation #%1") : tr("forced displacement #%1");
    else if(l.isTemperature())
        title = tr("temperature #%1");
    return title.arg(i);
}

QVariantList loadObject::values() const
{
    const Load l = load();
    QVariantList all;
    for(const Load::component c : {Load::X, Load::Z, Load::Phi})
    {
        // both temperatures have a field, because the type can be switched here
        if(!l.has(c) && !(l.isTemperature() && c != Load::Phi))
            continue;
        const loadValue v(l, c);
        all.append(QVariantMap{{"name", v.name}, {"value", l.has(c) ? l.value(c) : qQNaN()}, {"unit", QVariant::fromValue(v.unit)}, {"component", c}});
    }
    return all;
}

void loadObject::setValue(int component, double value)
{
    tw()->setLoadValue(i, Load::component(component), value);
    emit changed();
}

void loadObject::setType(int type)
{
    tw()->setLoadTyp(i, Load::form(type));
    emit changed();
}

QVariantList loadObject::types() const
{
    const Load l = load();
    const auto entry = [](Load::form type, const QString &icon)
    { return QVariantMap{{"type", int(type)}, {"icon", icon}}; };
    const auto entries = [&](std::initializer_list<Load::form> types)
    {
        QVariantList all;
        for(const Load::form type : types)
            all.append(entry(type, colinIcons::icon(type)));
        return all;
    };
    if(l.isDistributed())
        return entries({Load::increasingLinearLoad, Load::uniformlyDistibutedLoad, Load::decreasingLinearLoad});
    if(l.isTemperature())
        return entries({Load::tempChange, Load::tempDiffrence});
    if(l.isDouble())
        return {entry(l.has(Load::Phi) ? Load::doubleMomentLeft : Load::doubleLoadLeft, colinIcons::icon(Colin::DrawJoint)),
                entry(l.has(Load::Phi) ? Load::doubleMomentRight : Load::doubleLoadRight, "joint_r")};
    return {};
}

QVariantList loadObject::loadSets() const
{
    QVariantList all;
    if(exists())
        for(int s = 0; s < tw()->loadSet_n(); s++)
            all.append(entryOf(tw(), s));
    return all;
}

void loadObject::moveTo(int loadSet)
{
    tw()->beginScript(tr("change load set"));
    for(int j = 0; j < tw()->load_n(); j++)
        if((j == i || (load().isSelected() && tw()->load(j).isSelected())) && tw()->load(j).set() != loadSet)
            tw()->setLoadSet(j, loadSet);
    tw()->endScript();
}

void loadObject::moveToNew()
{
    tw()->beginScript(tr("change load set"));
    moveTo(file->addLoadSet());
    tw()->endScript();
}

void loadObject::copy()
{
    QByteArray xml;
    XmlWriter(&xml).writeLoad(*tw(), i);
    XmlWriter::toClipboard(xml);
}

void loadObject::cut()
{
    copy();
    remove();
}

void loadSetObject::setColor(const QColor &color)
{
    if(color != set().color())
        tw()->setLoadSetColor(i, color);
    emit changed();
}

QVariantList combinationObject::otherLoadSets() const
{
    QVariantList all;
    if(!exists())
        return all;
    QList<int> sets(tw()->loadSet_n());
    std::iota(sets.begin(), sets.end(), 0);
    sets.append(LoadSet::gravity);
    for(const int set : std::as_const(sets))
        if(!tw()->combination(i).contains(set))
            all.append(entryOf(tw(), set));
    return all;
}
