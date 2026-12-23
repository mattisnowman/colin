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
