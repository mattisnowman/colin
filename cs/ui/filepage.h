/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#include "calculationview.h"
#include "canvas.h"
#include "document.h"
#include "parttree.h"

/* One open file: the side bar with the tree and the calculation, and the drawing */
class filePage : public QSplitter
{
    Q_OBJECT
public:
    explicit filePage(QWidget *parent);
    ~filePage();

    document *doc() { return &doc_; }
    QTabWidget *sideBar() const { return sideBar_; }
    partTree *tree() const { return tree_; }
    canvas *view() const { return view_; }
    void setUnit(const unit &u);

    // all files have the same one
    void loadLayout();
    void saveLayout() const;

private:
    document doc_;
    QTabWidget *sideBar_;
    partTree *tree_;
    calculationView *calculation_;
    canvas *view_;
};

#endif // FILEPAGE_H
