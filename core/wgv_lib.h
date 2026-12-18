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

#ifndef WGV_LIB_H
#define WGV_LIB_H

#include <QCoreApplication>
#include <QObject>
#include <QSettings>

#include "wgv_mat.h"
#include "wgv_profile.h"

#define LIB wgv_lib::instance()

class wgv_lib : public QObject
{
    Q_OBJECT
public:
    static wgv_lib &instance()
    {
        if(!instance_)
            instance_ = new wgv_lib();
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
    QStringList matNames() const { return names(mats); }
    QStringList profileNames() const { return names(profiles); }

    const inline wgv_mat &mat(const int &i) const { return mats.at(i); }
    const inline wgv_mat &mat(const QString &_name) const { return mat(IndexFromMatByName(_name)); }
    int mats_n() const { return (mats.size()); }
    int IndexFromMatByName(const QString &_name) const { return indexFromName(mats, _name); }
    void addProfile(const wgv_profile &n);
    void editProfile(const int &nr, const wgv_profile &n);
    void removeProfile(const int &nr);

    const inline wgv_profile &Profile(const int &i) const { return profiles.at(i); }
    const inline wgv_profile &Profile(const QString &_name) const { return Profile(IndexFromProfileByName(_name)); }
    int profiles_n() const { return (profiles.size()); }
    int IndexFromProfileByName(const QString &_name) const { return indexFromName(profiles, _name); }
    void addMat(const wgv_mat &n);
    void editMat(const int &nr, const wgv_mat &n);
    void removeMat(const int &nr);

    // returns the index, an equal one with the same name is not added again
    int addMissing(wgv_mat m);
    int addMissing(wgv_profile p);

    void setCurrentMaterial(const int &i)
    {
        currentM = i;
        emit currentMChanged(i);
    }
    void setCurrentProfile(const int &i)
    {
        currentP = i;
        emit currentPChanged(i);
    }

    const inline int &currentMaterial() const { return currentM; }
    const inline int &currentProfile() const { return currentP; }

    void setUp();

signals:
    void matRemoved(const int &nr);
    void matEdited(const int &nr);
    void matAdded();

    void profileRemoved(const int &nr);
    void profileEdited(const int &nr);
    void profileAdded();

    void currentMChanged(const int &i);
    void currentPChanged(const int &i);

public slots:
    void dump();

private:
    wgv_lib();
    int currentM = 0;
    int currentP = 0;

    static wgv_lib *instance_;
    QList<wgv_mat> mats;
    QList<wgv_profile> profiles;
};

#endif // WGV_LIB_H
