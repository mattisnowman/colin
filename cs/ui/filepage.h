// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FILEPAGE_H
#define FILEPAGE_H

#include <QSplitter>
#include <QTabWidget>
#include <memory>

#include "calculationview.h"
#include "canvas.h"
#include "document.h"
#include "parttree.h"

/* One open file: the side bar with the tree and the calculation, and the drawing */
class filePage : public QSplitter
{
    Q_OBJECT
public:
    filePage(document *doc, QWidget *parent); // takes the document
    ~filePage();

    document *doc() const { return doc_.get(); }
    QTabWidget *sideBar() const { return sideBar_; }
    partTree *tree() const { return tree_; }
    canvas *view() const { return view_; }
    void setUnit(const unit &u);

    // all files have the same one
    void loadLayout();
    void saveLayout() const;

private:
    const std::unique_ptr<document> doc_;
    QTabWidget *sideBar_;
    partTree *tree_;
    calculationView *calculation_;
    canvas *view_;
};

#endif // FILEPAGE_H
