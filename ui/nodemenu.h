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

#ifndef NODEMENU_H
#define NODEMENU_H

#include <QLineEdit>
#include <QButtonGroup>

#include "colinmenu.h"
#include "wgv_tw.h"
#include "filelist.h"
#include "colinicons.h"

#include "colinhmultibutton.h"

class nodeMenu : public ColinMenu
{
    Q_OBJECT
public:
    static nodeMenu &instance()
    {
        if(!instance_)
            instance_ = new nodeMenu();
        return *instance_;
    }

    void set(const int &i);
signals:

public slots:

private slots:
    void bearChanged();
    void xChanged();
    void zChanged();
    void angleChanged();
    void actionTriggered();

private:
    void showAngle(const int &i);

    int cNode;
    nodeMenu();
    static nodeMenu *instance_;
    QLineEdit *x,
        *z,
        *alpha;
    ColinPushButtonPart *h,
        *v,
        *m;
    QButtonGroup *g;
};

#endif // NODEMENU_H
