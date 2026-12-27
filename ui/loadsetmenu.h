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

#ifndef LOADSETMENU_H
#define LOADSETMENU_H

#include <QMenu>
#include "structure.h"

/* submenu of the load menus: chooses the basic load set of a load
 * (of all selected loads if the load is one of them) */
class loadSetMenu : public QMenu
{
    Q_OBJECT
public:
    explicit loadSetMenu(QWidget *parent = 0);

    void set(const int &load);

    static QIcon icon(const QColor &color);
    static QIcon setsIcon(bool combination, bool add = false);

private slots:
    void setChosen(QAction *a);

private:
    int cLoad;
};

#endif // LOADSETMENU_H
