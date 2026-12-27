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

#include "filepage.h"

#include <QSettings>

#include "coverage.h"
#include "newslabel.h"

filePage::filePage(QWidget *parent) :
    QSplitter(parent)
{
    sideBar_ = new QTabWidget(this);
    sideBar_->setDocumentMode(true);
    tree_ = new partTree(&doc_, sideBar_);
    calculation_ = new calculationView(&doc_, sideBar_);
    sideBar_->addTab(tree_, tr("cross section"));
    sideBar_->addTab(calculation_, tr("calculation"));
    view_ = new canvas(&doc_, this);
    connect(calculation_, &calculationView::shown, view_, &canvas::showTriangles);
    newsLabel *news = new newsLabel(view_);
    connect(&doc_, &document::changed, news, [=, this]
            { news->setNews(describeMistakes(doc_.current())); });

    addWidget(sideBar_);
    addWidget(view_);
    setStretchFactor(1, 1); // the side bar keeps its width
    setSizes({560, 800});
    setChildrenCollapsible(false);
}

// the widgets use the document
filePage::~filePage()
{
    calculation_->disconnect(view_);
    delete sideBar_;
    delete view_;
}

void filePage::setUnit(const unit &u)
{
    view_->setUnit(u);
    tree_->setUnit(u);
    calculation_->setUnit(u);
}

void filePage::loadLayout()
{
    restoreState(QSettings().value("MainWindow/columns").toByteArray());
}

void filePage::saveLayout() const
{
    QSettings().setValue("MainWindow/columns", saveState());
}
