// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OBJECTTREE_H
#define OBJECTTREE_H

#include "treerow.h"

/* The tree with everything that is drawn: how it looks and how it is used. The last row
 * of a list adds an object. The programs only make the lists and rows */
class objectTree : public QTreeWidget
{
    Q_OBJECT
public:
    void editSelection();

protected:
    explicit objectTree(QWidget *parent);
    virtual QColor selectionColor() const = 0; // the one of the drawing

    QTreeWidgetItem *addList(const QIcon &icon, treeRow *newObject);
    void insertRow(QTreeWidgetItem *list, const int &i, treeRow *row);
    void updateRow(treeRow *row); // after a change of its object
    void deleteRow(QTreeWidgetItem *row);
    void fitTitles();

    void drawRow(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const final;
    void keyPressEvent(QKeyEvent *e) final;
    QModelIndex moveCursor(CursorAction action, Qt::KeyboardModifiers modifiers) final;

private:
    class cellDelegate;
    void storeWidth(QTreeWidgetItem *row);
    treeCell cell(const QModelIndex &index) const;
    void editCell(const QModelIndex &index);
};

#endif // OBJECTTREE_H
