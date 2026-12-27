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

#include "library.h"

Library *Library::instance_ = NULL;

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
    currentM = qMin(currentM, material_n() - 1);
    emit materialRemoved(nr);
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

void Library::setUp()
{
    if(crossSection_n() < 1)
        addCrossSection(CrossSection(1.06e-2, 1.126e-4, 0.24, "HEB 240"));
    if(material_n() < 1)
        addMaterial(Material(2.1e11, 1.2e-5, 7850, "steel"));
}
