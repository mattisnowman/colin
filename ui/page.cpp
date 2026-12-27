// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
