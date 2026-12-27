// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "viewpanel.h"

viewPanel::viewPanel(const QList<QAction *> &actions, QWidget *parent) :
    dropDown(parent)
{
    presenter = new viewPortPresenter(this);
    presenter->setFixedSize(250, 250);
    box->addWidget(presenter, 0, Qt::AlignHCenter);
    connect(presenter, SIGNAL(picked()),
                              this, SLOT(hide()));

    foreach(QAction *a, actions)
        addButton(a);
}
