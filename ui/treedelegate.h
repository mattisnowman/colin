// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
