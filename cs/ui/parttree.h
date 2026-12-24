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

#ifndef PARTTREE_H
#define PARTTREE_H

#include <QTreeWidget>

#include "document.h"
#include "unit.h"

/* All parts and their dimensions in one list for each shape, looks and works like the tree of Colin.
 * The last row of a list adds a part, or a point to a polygon */
class partTree : public QTreeWidget
{
    Q_OBJECT
public:
    explicit partTree(document *doc, QWidget *parent = nullptr);
    void setUnit(const unit &u);
    void editSelection(); // the current number or the first one of the selected part

protected:
    QModelIndex moveCursor(CursorAction action, Qt::KeyboardModifiers modifiers) override; // Tab goes to the next number
    void contextMenuEvent(QContextMenuEvent *e) override;

private:
    void fill();
    void fillPoints(QTreeWidgetItem *item, const part &p);
    void setValue(QTreeWidgetItem *item, int column, const dimension &d);
    double toMeters(const dimension &d, double number) const;
    void addNewRow(QTreeWidgetItem *list, part::Type type, const QString &icon);

    void showSelection();
    QTreeWidgetItem *partItem(int i) const;
    QList<int> selectedParts() const;

    void write(QTreeWidgetItem *item, int column); // to the document
    void writeNew(QTreeWidgetItem *row, int column);
    bool change(int i, const part &p, const QString &text); // false if it is not valid

    document *doc;
    unit lengthUnit;
};

#endif // PARTTREE_H
