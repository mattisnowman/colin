// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TREEVIEW_H
#define TREEVIEW_H

#include <QTreeWidget>

#include "structure.h"

class QMenu;
class treeRow;
struct treeCell;

/* All objects of the structure in lists. The rows are in treerows.h */
class treeView : public QTreeWidget
{
    Q_OBJECT
public:
    explicit treeView(Structure *tw, QWidget *parent = 0);

    void editSelection();
    void deleteSelection();

protected:
    void keyPressEvent(QKeyEvent *e) override;
    void drawRow(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QModelIndex moveCursor(CursorAction action, Qt::KeyboardModifiers modifiers) override;

private:
    class cellDelegate;
    typedef void (Structure::*numberSignal)(const int &);

    template <typename Row>
    QTreeWidgetItem *addList(const QIcon &icon, const int &count, numberSignal added, numberSignal changed, numberSignal erased);
    void updateRow(treeRow *row);
    void storeWidth(QTreeWidgetItem *row);
    void deleteRow(QTreeWidgetItem *row);
    void setHeader();

    void actualSelection();
    void selectedStructChanged();
    void disableSelection()
    {
        openScripts++;
        selectionisUpToDate = true;
    }
    void enableSelection()
    {
        if(--openScripts > 0) // a script can contain others
            return;
        selectionisUpToDate = false;
        actualSelection();
    }

    treeCell cell(const QModelIndex &index) const;
    void popupEditor(const QModelIndex &index);
    void editCell(const QModelIndex &index);

    void popupMenu(const QPoint &p);
    void chooseColor(const int &loadSet);
    void popupLoadSetMenu(const QPoint &p, const int &loadSet);
    void addLoadSetMenu(QMenu *menu, const int &combination);
    void popupCombinationMenu(const QPoint &p, const int &combination);
    void popupCombinedSetMenu(const QPoint &p, const int &combination, const int &part);

    QTreeWidgetItem *nodeParent;
    QTreeWidgetItem *beamParent;
    QTreeWidgetItem *forceParent;
    QTreeWidgetItem *temperatureParent;
    QTreeWidgetItem *displacementParent;
    QTreeWidgetItem *loadSetParent;
    QTreeWidgetItem *combinationParent;

    bool selectionisUpToDate;
    int openScripts;
    Structure *tw;
};

#endif // TREEVIEW_H
