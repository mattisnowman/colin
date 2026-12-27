// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FILEPAGE_H
#define FILEPAGE_H

#include <QSplitter>
#include <QTabWidget>
#include <memory>

#include "cwidget.h"
#include "document.h"
#include "newslabel.h"
#include "treeview.h"

/* One open file: its side bar with the tree and the calculation, and its viewports.
 * All files share the width of the side bar */
class filePage : public QSplitter
{
    Q_OBJECT
public:
    filePage(document *doc, QWidget *parent); // takes the document

    document *doc() const { return doc_.get(); }
    QTabWidget *sideBar() const { return sideBar_; }
    treeView *tree() const { return tree_; }
    cWidget *viewports() const { return viewports_; }
    newsLabel *news() const { return news_; }

    void loadLayout();
    void saveLayout() const;

    bool autoCalculate = false; // after every change

private:
    const std::unique_ptr<document> doc_;
    QTabWidget *sideBar_;
    treeView *tree_;
    cWidget *viewports_;
    newsLabel *news_;
};

#endif // FILEPAGE_H
