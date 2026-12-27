// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
