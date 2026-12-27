// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
    void keyPressEvent(QKeyEvent *e) override;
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
