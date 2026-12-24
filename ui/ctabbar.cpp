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

#include "ctabbar.h"

#include "colinicons.h"
#include "filelist.h"
#include "savefile.h"

cTabBar::cTabBar(QWidget *parent) :
    tabBar("Colin", colinIcons::svgIcon("node"), parent)
{
    filelist &files = filelist::instance();
    connect(&files, qOverload<int>(&filelist::currentChanged), this, &cTabBar::actualize);
    connect(&files, &filelist::recUsedCanged, this, &cTabBar::actualize);
    connect(&files, &filelist::fileClosed, this, &cTabBar::actualize);

    connect(this, &tabBar::selected, this, [&](int i)
            { files.changeCurrentTo(files.tabs().at(i)); });
    connect(this, &tabBar::closed, this, [&, this](int i)
            { closeFile(files.tabs().at(i), this); });
    connect(this, &tabBar::added, &files, &filelist::newFile);
    actualize();
}

void cTabBar::actualize()
{
    const filelist &files = filelist::instance();
    QList<tab> all;
    for(const int &t : files.tabs())
    {
        if(t == filelist::SettingsPage)
            all.append({tr("settings"), QIcon()});
        else if(t == filelist::LibraryPage)
            all.append({tr("library"), QIcon()});
        else
            all.append({files.filename(t), colinIcons::svgIcon("calc")}); // TODO: replace with a tab icon
    }
    setTabs(all, files.tabs().indexOf(files.currentIndex()));
}
