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

#ifndef TREEDELEGATE_H
#define TREEDELEGATE_H

#include <QItemDelegate>
#include <QComboBox>
#include <QKeyEvent>
#include <QCoreApplication>

#include "filelist.h"

class treeDelegate : public QItemDelegate
{
    Q_OBJECT
public:
    // what to enter in an empty cell of the rows to add something
    static const int hintRole = 33;

    explicit treeDelegate(QObject *parent = 0);
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const;
    void setEditorData(QWidget *editor, const QModelIndex &index) const;
    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const;

protected:
    bool eventFilter(QObject *obj, QEvent *event);

signals:
    void openPrevious();
    void openNext();
    void openPreviousItem();
    void openNextItem();

private slots:
    void emitCommitData();
};

#endif // TREEDELEGATE_H
