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

#include "viewpanel.h"

#include "viewportpresenter.h"

viewPanel::viewPanel(cWidget *c, const QList<QAction *> &actions, QWidget *parent) :
    dropDown(parent)
{
    viewPortPresenter *vp = new viewPortPresenter(c, this);
    vp->setFixedSize(250, 250);
    box->addWidget(vp, 0, Qt::AlignHCenter);
    connect(vp, SIGNAL(picked()),
                       this, SLOT(hide()));

    foreach(QAction *a, actions)
    {
        panelButton *b = new panelButton(a->icon(), a->text(), this);
        b->setIconSize(QSize(16, 16));
        b->setCheckable(a->isCheckable());
        b->setChecked(a->isChecked());
        box->addWidget(b);
        connect(a, SIGNAL(toggled(bool)),
                          b, SLOT(setChecked(bool)));
        connect(b, SIGNAL(clicked()),
                          this, SLOT(hide()));
        connect(b, SIGNAL(clicked()),
                          a, SLOT(trigger()));
    }
}
