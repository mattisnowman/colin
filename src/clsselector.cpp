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

#include "clsselector.h"

#include "filelist.h"

clsSelector::clsSelector(QWidget *parent) :
    QComboBox(parent)
{
    tw = 0;
    action = 0;
    setSizeAdjustPolicy(QComboBox::AdjustToContents);
    setFocusPolicy(Qt::NoFocus); // the keyboard belongs to the viewports
    setToolTip(tr("load combination whose results are shown"));

    connect(this, SIGNAL(activated(int)),
                         this, SLOT(choose(int)));

    connect(&filelist::instance(), SIGNAL(currentChanged(wgv_tw*)),
                                          this, SLOT(setTw(wgv_tw*)));
}

void clsSelector::setTw(wgv_tw *t)
{
    if(tw)
        tw->disconnect(this);
    tw = t;
    if(tw)
    {
        connect(tw, SIGNAL(destroyed(QObject*)), this, SLOT(dumpTw(QObject*)));
        connect(tw, SIGNAL(addedCLS(int)), this, SLOT(actualize()));
        connect(tw, SIGNAL(changedCLS(int)), this, SLOT(actualize()));
        connect(tw, SIGNAL(erasedCLS(int)), this, SLOT(actualize()));
        connect(tw, SIGNAL(changedActiveCLS()), this, SLOT(actualize()));
    }
    actualize();
}

void clsSelector::dumpTw(QObject *o)
{
    if(o == tw)
    {
        tw = 0;
        actualize();
    }
}

void clsSelector::actualize()
{
    clear();
    if(tw)
    {
        for(int i = 0; i < tw->cls_n(); i++)
            addItem(tw->cls(i).name());
        if(tw->cls_n() > 0)
            setCurrentIndex(tw->activeCLS());
    }
    if(action)
        action->setVisible(count() > 0);
}

void clsSelector::choose(const int &i)
{
    if(tw)
        tw->setActiveCLS(i);
}
