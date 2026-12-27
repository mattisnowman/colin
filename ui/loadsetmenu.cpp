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

#include "loadsetmenu.h"

#include <QPainter>
#include <QPixmap>

#include "colinicons.h"
#include "filelist.h"

enum
{
    newSet = -2,
    noSet = -1
}; // data of the actions, the index for all others

loadSetMenu::loadSetMenu(QWidget *parent) :
    QMenu(tr("load set"), parent)
{
    cLoad = -1;
    connect(this, SIGNAL(triggered(QAction*)),
                         this, SLOT(setChosen(QAction*)));
}

QIcon loadSetMenu::icon(const QColor &color)
{
    QPixmap pix(24, 24);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setPen(QPen(Qt::black, 1));
    p.setBrush(color);
    p.drawRect(4, 4, 15, 15);
    return QIcon(pix);
}

QIcon loadSetMenu::setsIcon(bool combination, bool add)
{
    if(combination)
        return colinIcons::svgIcon(add ? "cls_plus" : "cls");
    return colinIcons::svgIcon(add ? "bls_plus" : "bls");
}

void loadSetMenu::set(const int &load)
{
    const Structure *tw = filelist::instance().currentFile();
    cLoad = load;
    clear();

    QAction *a = addAction(tr("none"));
    a->setData(noSet);
    a->setCheckable(true);
    a->setChecked(tw->load(load).set() == -1);
    for(int i = 0; i < tw->loadSet_n(); i++)
    {
        a = addAction(icon(tw->loadSet(i).color()), tw->loadSet(i).name());
        a->setData(i);
        a->setCheckable(true);
        a->setChecked(tw->load(load).set() == i);
    }
    addSeparator();
    a = addAction(tr("new load set"));
    a->setData(newSet);
}

void loadSetMenu::setChosen(QAction *a)
{
    Structure *tw = filelist::instance().currentFile();
    if(!tw || cLoad < 0 || cLoad >= tw->load_n())
        return;

    QList<int> loads;
    if(tw->load(cLoad).isSelected())
    {
        for(int i = 0; i < tw->load_n(); i++)
            if(tw->load(i).isSelected())
                loads.append(i);
    }
    else
        loads.append(cLoad);

    tw->beginScript(tr("change load set"));
    int set = a->data().toInt();
    if(set == newSet)
        set = tw->addLoadSet(LoadSet(tr("load set %1").arg(tw->loadSet_n() + 1)));
    foreach(int i, loads)
        if(tw->load(i).set() != set)
            tw->setLoadSet(i, set);
    tw->endScript();
}
