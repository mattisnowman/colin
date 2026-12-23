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

#include <QSettings>

filePage::filePage(wgv_tw *tw, QWidget *parent) :
    QSplitter(parent)
{
    tree_ = new treeView(tw, this);
    viewports_ = new cWidget(tw, this);
    addWidget(tree_);
    addWidget(viewports_);
    setStretchFactor(1, 1); // the tree keeps its width
    setChildrenCollapsible(false);
}

void filePage::loadLayout()
{
    QSettings settings("clazzes.org", "Colin");
    restoreState(settings.value("MainWindow/splitter").toByteArray());
    for(int i = 0; i < 5; i++)
        tree_->setColumnWidth(i, settings.value(QString("tree/columnwidth%1").arg(i), 60).toInt());
}

void filePage::saveLayout() const
{
    QSettings settings("clazzes.org", "Colin");
    settings.setValue("MainWindow/splitter", saveState());
    for(int i = 0; i < 5; i++)
        settings.setValue(QString("tree/columnwidth%1").arg(i), tree_->columnWidth(i));
}
