// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "library.h"
#include "xmlreader.h"

#include <QFile>

Library::Library()
{
    QSettings settings("clazzes.org", "Colin");
    const int materialCount = settings.value("lib/matCount").toInt();
    for(int i = 0; i < materialCount; i++)
    {
        const QString key = QString("lib/mat%1_").arg(i);
        materials.append(Material(settings.value(key + "E").toDouble(),
                                  settings.value(key + "alphaT").toDouble(),
                                  settings.value(key + "rho").toDouble(),
                                  settings.value(key + "name").toString()));
    }

    const int crossSectionCount = settings.value("lib/profileCount").toInt();
    for(int i = 0; i < crossSectionCount; i++)
    {
        const QString key = QString("lib/profile%1_").arg(i);
        crossSections.append(CrossSection(settings.value(key + "A").toDouble(),
                                          settings.value(key + "I").toDouble(),
                                          settings.value(key + "h").toDouble(),
                                          settings.value(key + "name").toString()));
    }
    setUp();
}

// Index of t in the list, -1 if it is not there. If another one has the same
// name, t gets a new one.
template <typename T>
static int findOrRename(const QList<T> &list, T *t)
{
    const QString name = t->name();
    for(int n = 1;; n++)
    {
        const int i = Library::indexFromName(list, t->name());
        if(i < 0 || list.at(i) == *t)
            return i;
        t->setName(name + "(" + QString::number(n) + ")");
    }
}

int Library::addMissing(Material m)
{
    const int i = findOrRename(materials, &m);
    if(i >= 0)
        return i;
    addMaterial(m);
    return material_n() - 1;
}

int Library::addMissing(CrossSection p)
{
    const int i = findOrRename(crossSections, &p);
    if(i >= 0)
        return i;
    addCrossSection(p);
    return crossSection_n() - 1;
}

void Library::addCrossSection(const CrossSection &n)
{
    crossSections.append(n);
    emit crossSectionAdded();
}
void Library::editCrossSection(const int &nr, const CrossSection &n)
{
    crossSections[nr] = n;
    emit crossSectionEdited(nr);
}
void Library::removeCrossSection(const int &nr)
{
    crossSections.removeAt(nr);
    setUp();
    if(nr < currentP)
        currentP--;
    currentP = qMin(currentP, crossSection_n() - 1);
    emit crossSectionRemoved(nr);
}

void Library::addMaterial(const Material &n)
{
    materials.append(n);
    emit materialAdded();
}
void Library::editMaterial(const int &nr, const Material &n)
{
    materials[nr] = n;
    emit materialEdited(nr);
}
void Library::removeMaterial(const int &nr)
{
    materials.removeAt(nr);
    setUp();
    if(nr < currentM)
        currentM--;
    currentM = qMin(currentM, material_n() - 1);
    emit materialRemoved(nr);
}

void Library::keepOnly(const QStringList &files)
{
    materials.clear();
    crossSections.clear();
    currentM = currentP = 0;
    for(const QString &path : files)
    {
        QFile file(path);
        Structure notNeeded;
        if(file.open(QIODevice::ReadOnly))
            XmlReader(&notNeeded).read(&file); // adds the ones of its beams
    }
    setUp();
}

void Library::saveSettings() const
{
    QSettings settings("clazzes.org", "Colin");
    settings.remove("lib");
    settings.setValue("lib/matCount", material_n());
    settings.setValue("lib/profileCount", crossSection_n());
    for(int i = 0; i < material_n(); i++)
    {
        const QString key = QString("lib/mat%1_").arg(i);
        settings.setValue(key + "name", material(i).name());
        settings.setValue(key + "E", material(i).E());
        settings.setValue(key + "alphaT", material(i).alphaT());
        settings.setValue(key + "rho", material(i).rho());
    }

    for(int i = 0; i < crossSection_n(); i++)
    {
        const QString key = QString("lib/profile%1_").arg(i);
        settings.setValue(key + "name", crossSection(i).name());
        settings.setValue(key + "A", crossSection(i).A());
        settings.setValue(key + "I", crossSection(i).I());
        settings.setValue(key + "h", crossSection(i).h());
    }
}

QList<Material> Library::standardMaterials()
{
    // steel: EN 1993-1-1, 3.2.6
    // https://www.phd.eng.br/wp-content/uploads/2015/12/en.1993.1.1.2005.pdf
    // concrete C30/37: EN 1992-1-1, table 3.1 and 3.1.3(5)
    // https://www.phd.eng.br/wp-content/uploads/2015/12/en.1992.1.1.2004.pdf
    // timber C24 parallel to the grain: EN 338, table 1, printed in "Design of timber structures", volume 2, table 3.3
    // https://www.swedishwood.com/siteassets/5-publikationer/pdfer/sw-design-of-timber-structures-vol2-2022.pdf
    // expansion parallel to the grain: EN 1991-1-5, table C.1
    // https://www.phd.eng.br/wp-content/uploads/2015/12/en.1991.1.5.2003.pdf
    // densities: EN 1991-1-1, annex A, concrete with the usual reinforcement
    // https://www.phd.eng.br/wp-content/uploads/2015/12/en.1991.1.1.2002.pdf
    return {{2.1e11, 1.2e-5, 7850, "steel"},
            {3.3e10, 1e-5, 2500, "concrete"},
            {1.1e10, 5e-6, 420, "timber"}};
}

void Library::setUp()
{
    if(crossSection_n() < 1)
        addCrossSection(CrossSection(1.06e-2, 1.126e-4, 0.24, "HEB 240"));
    if(material_n() < 1)
        for(const Material &m : standardMaterials())
            addMaterial(m);
}
