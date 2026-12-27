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

#ifndef FILEPAGE_H
#define FILEPAGE_H

#include <QSplitter>
#include <QTabWidget>

#include "cwidget.h"
#include "newslabel.h"
#include "treeview.h"

/* The page of one file: its side bar with the tree and the calculation, and its viewports.
 * All files share the width of the side bar */
class filePage : public QSplitter
{
    Q_OBJECT
public:
    filePage(Structure *tw, QWidget *parent = 0);

    QTabWidget *sideBar() const { return sideBar_; }
    treeView *tree() const { return tree_; }
    cWidget *viewports() const { return viewports_; }
    newsLabel *news() const { return news_; }

    void loadLayout();
    void saveLayout() const;

    bool autoCalculate = false; // after every change

private:
    QTabWidget *sideBar_;
    treeView *tree_;
    cWidget *viewports_;
    newsLabel *news_;
};

#endif // FILEPAGE_H
