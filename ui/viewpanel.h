// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VIEWPANEL_H
#define VIEWPANEL_H

#include "dropdown.h"
#include "viewportpresenter.h"

/* The visible viewports */
class viewPanel : public dropDown
{
    Q_OBJECT
public:
    // the actions are shown as buttons below the viewports
    viewPanel(const QList<QAction *> &actions, QWidget *parent = 0);

    void setViewports(cWidget *c) { presenter->setViewports(c); }

private:
    viewPortPresenter *presenter;
};

#endif // VIEWPANEL_H
