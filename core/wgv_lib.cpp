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

#include "wgv_lib.h"

wgv_lib *wgv_lib::instance_ = NULL;

wgv_lib::wgv_lib()
{
    connect(qApp, SIGNAL(aboutToQuit()),
                         this, SLOT(dump()));

    QSettings settings("clazzes.org", "Colin");
    const int matCount = settings.value("lib/matCount").toInt();
    for(int i = 0; i < matCount; i++)
    {
        const QString key = QString("lib/mat%1_").arg(i);
        mats.append(wgv_mat(settings.value(key + "E").toDouble(),
                            settings.value(key + "alphaT").toDouble(),
                            settings.value(key + "rho").toDouble(),
                            settings.value(key + "name").toString()));
    }

    const int profileCount = settings.value("lib/profileCount").toInt();
    for(int i = 0; i < profileCount; i++)
    {
        const QString key = QString("lib/profile%1_").arg(i);
        profiles.append(wgv_profile(settings.value(key + "A").toDouble(),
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
        const int i = wgv_lib::indexFromName(list, t->name());
        if(i < 0 || list.at(i) == *t)
            return i;
        t->setName(name + "(" + QString::number(n) + ")");
    }
}

int wgv_lib::addMissing(wgv_mat m)
{
    const int i = findOrRename(mats, &m);
    if(i >= 0)
        return i;
    addMat(m);
    return mats_n() - 1;
}

int wgv_lib::addMissing(wgv_profile p)
{
    const int i = findOrRename(profiles, &p);
    if(i >= 0)
        return i;
    addProfile(p);
    return profiles_n() - 1;
}

void wgv_lib::addProfile(const wgv_profile &n)
{
    profiles.append(n);
    emit profileAdded();
}
void wgv_lib::editProfile(const int &nr, const wgv_profile &n)
{
    profiles[nr] = n;
    emit profileEdited(nr);
}
void wgv_lib::removeProfile(const int &nr)
{
    profiles.removeAt(nr);
    setUp();
    currentP = qMin(currentP, profiles_n() - 1);
    emit profileRemoved(nr);
}

void wgv_lib::addMat(const wgv_mat &n)
{
    mats.append(n);
    emit matAdded();
}
void wgv_lib::editMat(const int &nr, const wgv_mat &n)
{
    mats[nr] = n;
    emit matEdited(nr);
}
void wgv_lib::removeMat(const int &nr)
{
    mats.removeAt(nr);
    setUp();
    currentM = qMin(currentM, mats_n() - 1);
    emit matRemoved(nr);
}

void wgv_lib::dump()
{
    QSettings settings("clazzes.org", "Colin");
    settings.remove("lib");
    settings.setValue("lib/matCount", mats_n());
    settings.setValue("lib/profileCount", profiles_n());
    for(int i = 0; i < mats_n(); i++)
    {
        const QString key = QString("lib/mat%1_").arg(i);
        settings.setValue(key + "name", mat(i).name());
        settings.setValue(key + "E", mat(i).E());
        settings.setValue(key + "alphaT", mat(i).alphaT());
        settings.setValue(key + "rho", mat(i).rho());
    }

    for(int i = 0; i < profiles_n(); i++)
    {
        const QString key = QString("lib/profile%1_").arg(i);
        settings.setValue(key + "name", Profile(i).name());
        settings.setValue(key + "A", Profile(i).A());
        settings.setValue(key + "I", Profile(i).I());
        settings.setValue(key + "h", Profile(i).h());
    }
}

void wgv_lib::setUp()
{
    if(profiles_n() < 1)
        addProfile(wgv_profile(1.06e-2, 1.126e-4, 0.24, "HEB 240"));
    if(mats_n() < 1)
        addMat(wgv_mat(2.1e11, 1.2e-5, 7850, "steel"));
}
