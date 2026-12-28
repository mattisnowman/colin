// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "objecttree.h"

#include <QApplication>
#include <QComboBox>
#include <QHeaderView>
#include <QItemDelegate>
#include <QKeyEvent>
#include <QSignalBlocker>

#include "gridlines.h"
#include "svgicons.h"

// a combo box for the cells with choices, Up and Down go to the next row
class objectTree::cellDelegate : public QItemDelegate
{
public:
    explicit cellDelegate(objectTree *tree) :
        QItemDelegate(tree), tree(tree) {}

    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        const treeCell cell = tree->cell(index);
        if(cell.choices.isEmpty())
            return QItemDelegate::createEditor(parent, option, index);
        QComboBox *combo = new QComboBox(parent);
        for(int i = 0; i < cell.choices.size(); i++)
            combo->addItem(cell.choiceIcon ? cell.choiceIcon(cell.choices.at(i)) : QIcon(), cell.choices.at(i));
        combo->setEditable(cell.otherText);
        cellDelegate *self = const_cast<cellDelegate *>(this);
        connect(combo, &QComboBox::activated, self, [=]
                { self->writeAndClose(combo); });
        return combo;
    }

    void setEditorData(QWidget *editor, const QModelIndex &index) const override
    {
        if(QComboBox *combo = qobject_cast<QComboBox *>(editor))
            combo->setCurrentIndex(combo->findText(index.data(Qt::EditRole).toString()));
        else
            QItemDelegate::setEditorData(editor, index);
    }

    // Qt only asks the visible columns, the icons are in the first one
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        return QItemDelegate::sizeHint(option, index).expandedTo(QSize(0, tree->iconSize().height()));
    }

protected:
    bool eventFilter(QObject *editor, QEvent *event) override
    {
        const int key = event->type() == QEvent::KeyPress ? static_cast<QKeyEvent *>(event)->key() : 0;
        if(key != Qt::Key_Up && key != Qt::Key_Down)
            return QItemDelegate::eventFilter(editor, event);
        writeAndClose(static_cast<QWidget *>(editor));
        const QModelIndex i = tree->currentIndex(), next = key == Qt::Key_Up ? tree->indexAbove(i) : tree->indexBelow(i);
        if(next.isValid())
            tree->setCurrentIndex(next);
        tree->editCell(next);
        return true;
    }

private:
    void writeAndClose(QWidget *editor)
    {
        emit commitData(editor);
        emit closeEditor(editor);
    }

    objectTree *tree;
};

objectTree::objectTree(QWidget *parent) :
    QTreeWidget(parent)
{
    setColumnCount(6);
    setHeaderHidden(true); // every list has its own titles
    // the first column fits its texts, the others share the rest
    header()->setStretchLastSection(false);
    header()->setSectionResizeMode(QHeaderView::Stretch);
    header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    setSelectionMode(ExtendedSelection);
    setItemDelegate(new cellDelegate(this));
    setEditTriggers(NoEditTriggers); // see editCell()
    setTabKeyNavigation(true);
    setIconSize(svgIcons::iconSize());
    setAllColumnsShowFocus(true);
    setAlternatingRowColors(true);
    setUniformRowHeights(true);

    connect(this, &objectTree::clicked, this, [this](const QModelIndex &index)
            {
                if(QGuiApplication::keyboardModifiers() == Qt::NoModifier) // they select several rows
                    editCell(index); });
}

void objectTree::drawRow(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    QStyleOptionViewItem pale(option);
    pale.palette.setColor(QPalette::Highlight, paleColor(selectionColor(), palette().color(QPalette::Base)));
    pale.palette.setColor(QPalette::HighlightedText, palette().color(QPalette::Text));
    QTreeWidget::drawRow(p, pale, index);
}

QTreeWidgetItem *objectTree::addList(const QIcon &icon, treeRow *newObject)
{
    QTreeWidgetItem *list = new QTreeWidgetItem(this);
    list->setIcon(0, icon);
    list->addChild(newObject);
    list->setExpanded(true);
    updateRow(newObject);
    return list;
}

void objectTree::insertRow(QTreeWidgetItem *list, const int &i, treeRow *row)
{
    const QSignalBlocker blocker(this);
    list->insertChild(i, row);
    updateRow(row);
}

void objectTree::updateRow(treeRow *row)
{
    const QSignalBlocker blocker(this);
    while(row->childCount() > row->partCount())
        deleteRow(row->child(row->childCount() - 1));
    while(row->childCount() < row->partCount())
        row->addChild(new treeRow);
    if(row->isHidden() == row->isShown()) // Qt would arrange all rows again
        row->setHidden(!row->isShown());
    storeWidth(row);
    for(int i = 0; i < row->childCount(); i++)
        storeWidth(row->child(i));
    viewport()->update(); // other rows can show the number or the name of this one
}

// Qt measures the whole first column again when this changes, it takes long
void objectTree::storeWidth(QTreeWidgetItem *row)
{
    row->QTreeWidgetItem::setData(0, Qt::UserRole, sizeHintForIndex(indexFromItem(row)).width());
}

void objectTree::deleteRow(QTreeWidgetItem *row)
{
    QTreeWidgetItem *parent = row->parent(), *next;
    int i = parent->indexOfChild(row);
    do
        next = parent->child(++i);
    while(next && next->isHidden());
    if(QWidget *editor = indexWidget(currentIndex())) // its value could get into another object
        closeEditor(editor, QAbstractItemDelegate::NoHint);
    if(currentItem() == row || (currentItem() && currentItem()->parent() == row)) // Qt would also select the next one
        setCurrentItem(next ? next : parent, currentColumn(), QItemSelectionModel::NoUpdate);
    delete row;
}

// no column gets narrower than the longest title
void objectTree::fitTitles()
{
    int width = 0;
    for(int i = 0; i < topLevelItemCount(); i++)
        for(int j = 1; j < columnCount(); j++)
            width = qMax(width, sizeHintForIndex(indexFromItem(topLevelItem(i), j)).width());
    header()->setMinimumSectionSize(width);
}

void objectTree::keyPressEvent(QKeyEvent *e)
{
    // the keys start at the selected row, it can be selected in the drawing
    if(selectedItems().count() == 1)
        setCurrentItem(selectedItems().at(0), currentColumn(), QItemSelectionModel::NoUpdate);
    QTreeWidget::keyPressEvent(e);
    if(e->key() == Qt::Key_Tab || e->key() == Qt::Key_Backtab)
        editCell(currentIndex());
}

treeCell objectTree::cell(const QModelIndex &index) const
{
    const treeRow *row = dynamic_cast<const treeRow *>(itemFromIndex(index)); // not the titles of the lists
    return row ? row->cell(index.column()) : treeCell();
}

void objectTree::editCell(const QModelIndex &index)
{
    if(!cell(index).editable)
        return;
    selectionModel()->setCurrentIndex(index, QItemSelectionModel::NoUpdate);
    edit(index);
}

// Tab goes to the next cell that can be edited, also in the next row. The last row of a list
// is followed by itself, to add one object after the other
QModelIndex objectTree::moveCursor(CursorAction action, Qt::KeyboardModifiers modifiers)
{
    if(!currentIndex().isValid() || (action != MoveNext && action != MovePrevious))
        return QTreeWidget::moveCursor(action, modifiers);
    const bool next = action == MoveNext;
    QModelIndex i = currentIndex();
    do
    {
        const int column = i.column() + (next ? 1 : -1);
        if(column >= 0 && column < columnCount())
            i = i.siblingAtColumn(column);
        else
        {
            const treeRow *row = dynamic_cast<const treeRow *>(itemFromIndex(i));
            const bool stays = next && row && row->isNew();
            i = (stays ? i : (next ? indexBelow(i) : indexAbove(i))).siblingAtColumn(next ? 0 : columnCount() - 1);
        }
    } while(i.isValid() && i != currentIndex() && !cell(i).editable);
    return i;
}

void objectTree::editSelection()
{
    treeRow *row = selectedItems().isEmpty() ? nullptr : dynamic_cast<treeRow *>(selectedItems().at(0)); // not the title of a list
    if(!row)
        return;
    setFocus(); // an open editor writes its value
    if(!selectedItems().contains(currentItem()) || !cell(currentIndex()).editable)
    {
        setCurrentItem(row, row->mainColumn(), QItemSelectionModel::NoUpdate);
        row->setExpanded(row->isExpanded() || !cell(currentIndex()).editable); // its parts have the values
    }
    scrollToItem(currentItem()); // also opens its list
    editCell(cell(currentIndex()).editable ? currentIndex() : moveCursor(MoveNext, Qt::NoModifier));
}
