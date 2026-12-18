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

#ifndef CLSSELECTOR_H
#define CLSSELECTOR_H

#include <QComboBox>
#include <QAction>
#include "wgv_tw.h"

/* chooses the load combination whose results are shown,
 * hidden as long as the current file has no combinations */
class clsSelector : public QComboBox
{
    Q_OBJECT
public:
    explicit clsSelector(QWidget *parent = 0);

    // widgets in a toolbar are hidden by their action
    void setAction(QAction *a)
    {
        action = a;
        actualize();
    }

public slots:
    void setTw(wgv_tw *t);
    void dumpTw(QObject *o);
    void actualize();

private slots:
    void choose(const int &i);

private:
    wgv_tw *tw;
    QAction *action;
};

#endif // CLSSELECTOR_H
