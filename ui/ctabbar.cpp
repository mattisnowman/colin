// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
            all.append({files.file(t)->name(), colinIcons::svgIcon("calc")}); // TODO: replace with a tab icon
    }
    setTabs(all, files.tabs().indexOf(files.currentIndex()));
}
