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

#ifndef LIBRARY_H
#define LIBRARY_H

#include <QCoreApplication>
#include <QObject>
#include <QSettings>

#include "material.h"
#include "crosssection.h"

#define LIB Library::instance()

class Library : public QObject
{
    Q_OBJECT
public:
    static Library &instance()
    {
        if(!instance_)
            instance_ = new Library();
        return *instance_;
    }

    // index of the one with this name or -1
    template <typename T>
    static int indexFromName(const QList<T> &list, const QString &name)
    {
        for(int i = 0; i < list.size(); i++)
        {
            if(list.at(i).name() == name)
                return i;
        }
        return -1;
    }

    template <typename T>
    static QStringList names(const QList<T> &list)
    {
        QStringList n;
        for(const T &t : list)
            n.append(t.name());
        return n;
    }
    QStringList materialNames() const { return names(materials); }
    QStringList crossSectionNames() const { return names(crossSections); }

    const inline Material &material(const int &i) const { return materials.at(i); }
    const inline Material &material(const QString &_name) const { return material(IndexFromMaterialByName(_name)); }
    int material_n() const { return (materials.size()); }
    int IndexFromMaterialByName(const QString &_name) const { return indexFromName(materials, _name); }
    void addCrossSection(const CrossSection &n);
    void editCrossSection(const int &nr, const CrossSection &n);
    void removeCrossSection(const int &nr);

    const inline CrossSection &crossSection(const int &i) const { return crossSections.at(i); }
    const inline CrossSection &crossSection(const QString &_name) const { return crossSection(IndexFromCrossSectionByName(_name)); }
    int crossSection_n() const { return (crossSections.size()); }
    int IndexFromCrossSectionByName(const QString &_name) const { return indexFromName(crossSections, _name); }
    void addMaterial(const Material &n);
    void editMaterial(const int &nr, const Material &n);
    void removeMaterial(const int &nr);

    // returns the index, an equal one with the same name is not added again
    int addMissing(Material m);
    int addMissing(CrossSection p);

    // of new beams
    void setCurrentMaterial(const int &i) { currentM = i; }
    void setCurrentCrossSection(const int &i) { currentP = i; }

    const inline int &currentMaterial() const { return currentM; }
    const inline int &currentCrossSection() const { return currentP; }

    void saveSettings() const;

signals:
    void materialRemoved(const int &nr);
    void materialEdited(const int &nr);
    void materialAdded();

    void crossSectionRemoved(const int &nr);
    void crossSectionEdited(const int &nr);
    void crossSectionAdded();

private:
    Library();
    void setUp(); // there is always one material and one cross section
    int currentM = 0;
    int currentP = 0;

    static Library *instance_;
    QList<Material> materials;
    QList<CrossSection> crossSections;
};

#endif // LIBRARY_H
