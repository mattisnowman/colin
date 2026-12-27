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

#include "filepage.h"

#include "calculationview.h"
#include "newslabel.h"

#include <QSettings>

filePage::filePage(Structure *tw, QWidget *parent) :
    QSplitter(parent)
{
    sideBar_ = new QTabWidget(this);
    sideBar_->setDocumentMode(true);
    tree_ = new treeView(tw, sideBar_);
    calculationView *calculation = new calculationView(tw, sideBar_);
    sideBar_->addTab(tree_, tr("structure"));
    sideBar_->addTab(calculation, tr("calculation"));
    viewports_ = new cWidget(tw, this);
    connect(calculation, &calculationView::pointed, viewports_, &cWidget::setMarks);
    addWidget(sideBar_);
    addWidget(viewports_);
    setStretchFactor(1, 1); // the side bar keeps its width
    setChildrenCollapsible(false);

    newsLabel *news = new newsLabel(viewports_);
    const auto showWarnings = [=]
    { news->setNews(tw->warnings()); };
    connect(tw, &Structure::selectionChanged, news, showWarnings); // also after a calculation
    connect(tw, &Structure::outdated, news, showWarnings, Qt::QueuedConnection); // the structure is just being changed
    showWarnings();
}

void filePage::loadLayout()
{
    QSettings settings("clazzes.org", "Colin");
    restoreState(settings.value("MainWindow/splitter").toByteArray());
}

void filePage::saveLayout() const
{
    QSettings settings("clazzes.org", "Colin");
    settings.setValue("MainWindow/splitter", saveState());
}
