// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "librarylist.h"

#include "standardcrosssections.h"
#include "svgicons.h"

libraryList::libraryList(const QString &title, const QString &icon) :
    title(title), icon(icon)
{
    connect(&unitSettings::instance(), &unitSettings::settingschanged, this, &libraryList::changed);
    connect(&LIB, &Library::crossSectionAdded, this, &libraryList::changed);
    connect(&LIB, &Library::crossSectionEdited, this, &libraryList::changed);
    connect(&LIB, &Library::crossSectionRemoved, this, &libraryList::changed);
    connect(&LIB, &Library::materialAdded, this, &libraryList::changed);
    connect(&LIB, &Library::materialEdited, this, &libraryList::changed);
    connect(&LIB, &Library::materialRemoved, this, &libraryList::changed);
}

QStringList libraryList::columns() const
{
    QStringList all;
    for(const number &n : kinds())
        all.append(n.name + " [" + n.unit.name + "]");
    return all;
}

QVariantList libraryList::rows() const
{
    const QList<number> all = kinds();
    const QStringList entries = names();
    QVariantList rows;
    for(int i = 0; i < entries.size(); i++)
    {
        const QList<double> n = numbers(i);
        QStringList values;
        for(int j = 0; j < n.size(); j++)
            values.append(unitSettings::instance().shortText(n.at(j) * all.at(j).unit.factor));
        rows.append(QVariantMap{{"icon", icon}, {"name", entries.at(i)}, {"values", values}, {"isBold", i == current()}});
    }
    rows.append(QVariantMap{{"icon", icon + "_plus"}, {"name", tr("add")}, {"values", QStringList(all.size())}, {"isHint", true}});
    return rows;
}

void libraryList::write(int row, int column, const QString &input)
{
    const QString text = input.trimmed();
    const QStringList all = names();
    const bool isNew = row == all.size();

    // the cells show rounded numbers, so all others are taken from the library.
    // a new one starts with the numbers of the current one
    QString name = all.value(row);
    QList<double> n = numbers(isNew ? current() : row);
    bool ok;
    if(column == 0)
    {
        ok = !text.isEmpty() && !all.contains(text);
        name = text;
    }
    else
    {
        double &value = n[column - 1];
        value = unitSettings::toNumber(text, &ok) / kinds().at(column - 1).unit.factor;
        ok = ok && value > 0;
    }
    if(!ok)
        return;
    set(row, name, n);
    if(isNew)
        use(row);
}

void libraryList::use(int row)
{
    setCurrent(row);
    emit changed();
}

QVariantList crossSectionList::standard() const
{
    QVariantList all;
    for(const auto &[name, series] : standardCrossSections().asKeyValueRange())
        all.append(QVariantMap{{"name", name}, {"sizes", Library::names(series)}});
    return all;
}

void crossSectionList::addStandard(int i, int size)
{
    use(LIB.addMissing(standardCrossSections().values().at(i).at(size)));
}

QList<libraryList::number> crossSectionList::kinds() const
{
    const unitSettings &units = unitSettings::instance();
    return {{"A", units.area()}, {"I", units.inertia()}, {"h", units.height()}};
}

QList<double> crossSectionList::numbers(int i) const
{
    const CrossSection &p = LIB.crossSection(i);
    return {p.A(), p.I(), p.h()};
}

void crossSectionList::set(int i, const QString &name, const QList<double> &n)
{
    const CrossSection p(n.at(0), n.at(1), n.at(2), name);
    if(i < LIB.crossSection_n())
        LIB.editCrossSection(i, p);
    else
        LIB.addCrossSection(p);
}

QVariantList materialList::standard() const
{
    QVariantList all;
    for(const Material &m : Library::standardMaterials())
        all.append(QVariantMap{{"name", m.name()}, {"sizes", QStringList()}});
    return all;
}

void materialList::addStandard(int i, int)
{
    use(LIB.addMissing(Library::standardMaterials().at(i)));
}

QList<libraryList::number> materialList::kinds() const
{
    return {{"E", unitSettings::instance().stress()}, {"α", {"1/K"}}, {"ρ", {"kg/m³"}}};
}

QList<double> materialList::numbers(int i) const
{
    const Material &m = LIB.material(i);
    return {m.E(), m.alphaT(), m.rho()};
}

void materialList::set(int i, const QString &name, const QList<double> &n)
{
    const Material m(n.at(0), n.at(1), n.at(2), name);
    if(i < LIB.material_n())
        LIB.editMaterial(i, m);
    else
        LIB.addMaterial(m);
}
