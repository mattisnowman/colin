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

#include "page.h"

#include <QHeaderView>

#include "colinicons.h"

page::page(QWidget *parent) :
    QScrollArea(parent)
{
    setFrameShape(NoFrame);
    setWidgetResizable(true);
    setWidget(new QWidget(this));
    widget()->setContentsMargins(40, 0, 40, 20); // the titles have their own space above
    widget()->setBackgroundRole(QPalette::Base);
}

pageTitle::pageTitle(const QString &text, QWidget *parent) :
    QLabel(text, parent)
{
    setFont(titleFont(font()));
    setContentsMargins(0, 24, 0, 0);
}

QFont pageTitle::titleFont(QFont f)
{
    f.setPointSizeF(f.pointSizeF() * 1.4);
    f.setBold(true);
    return f;
}

pageList::pageList(QWidget *parent) :
    QTableWidget(parent)
{
    setFrameShape(NoFrame);
    setSelectionBehavior(SelectRows);
    setAlternatingRowColors(true);
    setIconSize(colinIcons::iconSize());
    setShowGrid(false);
    verticalHeader()->hide();
    setValues({});
    horizontalHeader()->setHighlightSections(false);
    horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    horizontalHeader()->setSectionResizeMode(iconColumn, QHeaderView::ResizeToContents);
}

void pageList::setValues(const QStringList &titles)
{
    setColumnCount(firstValue + titles.size());
    setHorizontalHeaderLabels(QStringList{"", tr("name")} + titles);
}

void pageList::addRow(const QIcon &icon, const QString &name)
{
    const int row = rowCount();
    insertRow(row);
    for(int j = 0; j < columnCount(); j++)
    {
        setItem(row, j, new QTableWidgetItem());
        item(row, j)->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
    }
    item(row, iconColumn)->setIcon(icon);
    item(row, nameColumn)->setText(name);
}

void pageList::showAllRows()
{
    setFixedHeight(horizontalHeader()->sizeHint().height() + verticalHeader()->length() + 2 * frameWidth());
}
