// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LIBRARY_H
#define LIBRARY_H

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
        static Library *const instance = new Library();
        return *instance;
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

    static QList<Material> standardMaterials();
    void keepOnly(const QStringList &files); // what is used in them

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

    QList<Material> materials;
    QList<CrossSection> crossSections;
};

#endif // LIBRARY_H
