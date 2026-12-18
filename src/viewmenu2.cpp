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

#include "viewmenu2.h"
#include "colinicons.h"
#include "shortcutsettings.h"

viewMenu2::viewMenu2(cWidget *c, QWidget *parent) :
    QMenu(parent)
{
    centralWidget = c;

    QAction *a = addAction(tr("fullscreen"));
    a->setCheckable(true);
    addAction(colinIcons::svgIcon("zoom_all"), tr("show all"), c, SLOT(showAll()));

    neededHeight = 0;

    vp = new viewPortPresenter(c, this);
    vp->setFixedSize(250, 250);
    setFixedWidth(254);

    connect(a, SIGNAL(toggled(bool)),
                      this, SLOT(emitFullScreen(bool)));
}

void viewMenu2::showEvent(QShowEvent *)
{
    if(neededHeight == 0)
    {
        setFixedHeight(height() + 254);
        neededHeight = height();
        vp->setGeometry(2, height() - 252, 250, 250);
    }
}

void viewMenu2::emitFullScreen(const bool &on)
{
    emit fullScreenRequested(on);
}
