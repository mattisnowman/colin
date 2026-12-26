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

#ifndef TREEVIEW_H
#define TREEVIEW_H

#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QKeyEvent>

#include "treedelegate.h"

class treeView : public QTreeWidget
{
    Q_OBJECT
public:
    explicit treeView(wgv_tw *tw, QWidget *parent = 0);

    void insertRow(QTreeWidgetItem *parent, const int &i, QTreeWidgetItem *row);
    void deleteRow(QTreeWidgetItem *row);
    void removeRow(QTreeWidgetItem *parent, const int &i);
    void recount(QTreeWidgetItem *parent, const int &i);
    void fill();

    void keyPressEvent(QKeyEvent *e);
    void drawRow(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const;

signals:

public slots:

    void actualSelection();
    void actualEH();
    void selectedStructChanged();

    void popupEditor(const QModelIndex &index);
    void editSelection();
    void deleteSelection();
    void popupMenu(const QPoint &p);

    void addNode(const int &i);
    void addBeam(const int &i);
    void addLoad(const int &i);

    void removeNode(const int &i);
    void removeBeam(const int &i);
    void removeLoad(const int &i);

    void setNode(const int &i, const wgv_node &n);
    void setBeam(const int &i, const wgv_beam &b);
    void setLoad(const int &i, const wgv_load &l);

    void setNode(const int &i) { setNode(i, tw->node(i)); }
    void setBeam(const int &i) { setBeam(i, tw->beam(i)); }
    void setLoad(const int &i) { setLoad(i, tw->load(i)); }

    // load sets and load combinations
    void addBLS(const int &i);
    void addCLS(const int &i);
    void removeBLS(const int &i);
    void removeCLS(const int &i);
    void setBLS(const int &i);
    void setCLS(const int &i);
    void actualizeBeams();
    void actualizeBLS();
    void actualizeCLS();

    void writeData(QTreeWidgetItem *item, int column);

    void disableSelection() { selectionisUpToDate = true; }
    void enableSelection()
    {
        selectionisUpToDate = false;
        actualSelection();
    }

    void nextColumn() { openNextEditor(1); }
    void previousColumn() { openNextEditor(-1); }
    void nextItem();
    void previousItem();

private:
    void setHeader();
    QTreeWidgetItem *nodeParent;
    QTreeWidgetItem *beamParent;
    QTreeWidgetItem *loadParent;
    QTreeWidgetItem *blsParent;
    QTreeWidgetItem *clsParent;

    // the last row of every list and of every combination adds a new one
    QTreeWidgetItem *newRow(const int &kind, const QStringList &hints, const QIcon &icon);
    int rowCount(const QTreeWidgetItem *parent) const
    {
        return qMax(parent->childCount() - 1, 0);
    }

    static bool isEditable(const QTreeWidgetItem *item, const int &column);
    void openEditor(QTreeWidgetItem *item, const int &column);
    void openNextEditor(const int &step);
    void closeOpenEditor();
    void showHint(QTreeWidgetItem *item, const int &column);
    static QString springText(const bool &locked, const double &c);
    static void showEnds(QTreeWidgetItem *item, const wgv_beam &b);
    void actualizePositions();
    static QString loadTitle(const int &i, const wgv_load &l);
    void showPlace(QTreeWidgetItem *item, const wgv_load &l);
    void showSet(QTreeWidgetItem *item, const wgv_load &l);
    void chooseColor(const int &bls);
    void popupBLSMenu(const QPoint &p, const int &bls);
    void addLoadSetMenu(QMenu *menu, const int &cls);
    void popupCLSMenu(const QPoint &p, const int &cls);
    void popupCLSBLSMenu(const QPoint &p, const int &cls, const int &part);

    int opencolumn;
    QTreeWidgetItem *openitem;

    bool selectionisUpToDate;
    wgv_tw *tw;
    treeDelegate *delegate;
};

#endif // TREEVIEW_H
