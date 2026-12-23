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

#include "cwidget.h"
#include "treeview.h"

/* The page of one file: its tree and its viewports.
 * All files share the width of the tree */
class filePage : public QSplitter
{
    Q_OBJECT
public:
    filePage(wgv_tw *tw, bool autoCalc, QWidget *parent = 0);

    treeView *tree() const { return tree_; }
    cWidget *viewports() const { return viewports_; }

    void loadLayout();
    void saveLayout() const;

    bool autoCalculate; // after every change

private:
    treeView *tree_;
    cWidget *viewports_;
};

#endif // FILEPAGE_H
