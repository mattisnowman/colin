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

#include "parttree.h"

#include <QComboBox>
#include <QContextMenuEvent>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QSignalBlocker>
#include <QStyledItemDelegate>
#include <cmath>

#include "svgicons.h"

enum
{
    partRole = Qt::UserRole, // the number of the part in the rows of the parts
    hintRole                 // what to enter in the rows to add something
};

// a number, not an empty cell or a title
static bool isNumber(const QModelIndex &i)
{
    return i.parent().isValid() && i.column() > 0 && !i.data().toString().isEmpty();
}

static bool isNew(const QTreeWidgetItem *item)
{
    return item->data(1, hintRole).isValid();
}

namespace
{
    class partDelegate : public QStyledItemDelegate
    {
    public:
        using QStyledItemDelegate::QStyledItemDelegate;

        QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const override
        {
            if(isNumber(index))
                return QStyledItemDelegate::createEditor(parent, option, index);
            if(index.column() > 0 || !index.data(partRole).isValid())
                return nullptr;
            QComboBox *combo = new QComboBox(parent);
            combo->addItems({tr("area"), tr("hole")});
            partDelegate *self = const_cast<partDelegate *>(this);
            connect(combo, &QComboBox::activated, self, [=]
                    {
                        emit self->commitData(combo);
                        emit self->closeEditor(combo); });
            return combo;
        }
        void initStyleOption(QStyleOptionViewItem *option, const QModelIndex &index) const override
        {
            QStyledItemDelegate::initStyleOption(option, index);
            if(index.data(hintRole).isValid())
                option->state &= ~QStyle::State_Enabled; // gray
        }
        void setEditorData(QWidget *editor, const QModelIndex &index) const override
        {
            if(QComboBox *combo = qobject_cast<QComboBox *>(editor))
                combo->setCurrentText(index.data().toString().section(' ', 1)); // without the number
            else if(index.data() != index.data(hintRole))                       // the editor starts empty instead of with the hint
                QStyledItemDelegate::setEditorData(editor, index);
        }
    };
} // namespace

partTree::partTree(document *doc, QWidget *parent) :
    QTreeWidget(parent), doc(doc), lengthUnit(unit::all().first())
{
    setColumnCount(6);
    setHeaderHidden(true); // every list has its own titles
    // the first column fits its texts, the others share the rest
    header()->setStretchLastSection(false);
    header()->setSectionResizeMode(QHeaderView::Stretch);
    header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    setSelectionMode(ExtendedSelection);
    setItemDelegate(new partDelegate(this));
    setIconSize(svgIcons::iconSize());
    setAllColumnsShowFocus(true);
    setAlternatingRowColors(true);
    setUniformRowHeights(true);
    setExpandsOnDoubleClick(false);
    setEditTriggers(DoubleClicked | EditKeyPressed | AnyKeyPressed);

    for(const part::Type type : {part::Rectangle, part::Circle, part::Sector, part::Polygon})
    {
        QTreeWidgetItem *list = new QTreeWidgetItem(this);
        list->setIcon(0, svgIcons::svgIcon(part::name(type)));
        list->setText(0, part::name(type) + "s");
        if(type != part::Polygon) // it is drawn
            addNewRow(list, type, part::name(type) + "_plus");
        list->setExpanded(true);
    }
    setUnit(lengthUnit);

    connect(doc, &document::changed, this, &partTree::fill);
    connect(doc, &document::selectionChanged, this, &partTree::showSelection);
    connect(this, &QTreeWidget::itemSelectionChanged, this, [this]
            { this->doc->select(selectedParts()); });
    connect(this, &QTreeWidget::itemChanged, this, &partTree::write);
}

// the last row, it adds something
void partTree::addNewRow(QTreeWidgetItem *list, part::Type type, const QString &icon)
{
    QTreeWidgetItem *row = new QTreeWidgetItem(list);
    row->setIcon(0, svgIcons::svgIcon(icon));
    row->setFlags(row->flags() | Qt::ItemIsEditable);
    const QList<dimension> dimensions = part::standard(type).dimensions();
    for(int j = 0; j < dimensions.size(); j++)
    {
        const bool upright = type == part::Rectangle && dimensions[j].kind == dimension::Angle; // if nothing else is entered
        row->setData(j + 1, hintRole, upright ? "0" : dimensions[j].name);
        row->setText(j + 1, row->data(j + 1, hintRole).toString());
    }
}

void partTree::setUnit(const unit &u)
{
    lengthUnit = u;
    {
        const QSignalBlocker blocker(this);
        for(const part::Type type : {part::Rectangle, part::Circle, part::Sector, part::Polygon})
        {
            const QList<dimension> dimensions = part::standard(type).dimensions();
            for(int j = 0; j < dimensions.size(); j++)
                topLevelItem(type)->setText(j + 1, dimensions[j].name + (dimensions[j].kind == dimension::Angle ? "[°]" : "[" + u.name + "]"));
        }
    }
    fill();
}

double partTree::toMeters(const dimension &d, double number) const
{
    return d.kind == dimension::Angle ? number : number / lengthUnit.factor;
}

void partTree::setValue(QTreeWidgetItem *item, int column, const dimension &d)
{
    // turned corners have endless decimals
    item->setText(column, editText(d.kind == dimension::Angle ? std::round(d.value * 1e3) / 1e3
                                                              : std::round(d.value * 1e6) / 1e6 * lengthUnit.factor));
}

// The rows before the last one, which adds something. Keeps the items, one of them might be edited
static void setRowCount(QTreeWidgetItem *list, int count, bool hasNew)
{
    while(list->childCount() - hasNew > count)
        delete list->child(list->childCount() - 1 - hasNew);
    while(list->childCount() - hasNew < count)
    {
        QTreeWidgetItem *item = new QTreeWidgetItem;
        item->setFlags(item->flags() | Qt::ItemIsEditable);
        list->insertChild(list->childCount() - hasNew, item);
    }
}

void partTree::fill()
{
    const QSignalBlocker blocker(this);
    const QList<part> &parts = doc->current().parts;
    for(int type = 0; type < topLevelItemCount(); type++)
    {
        QTreeWidgetItem *list = topLevelItem(type);
        QList<int> members;
        for(int i = 0; i < parts.size(); i++)
            if(parts[i].type() == type)
                members.append(i);
        setRowCount(list, members.size(), type != part::Polygon);

        for(int row = 0; row < members.size(); row++)
        {
            const part &p = parts[members[row]];
            QTreeWidgetItem *item = list->child(row);
            item->setData(0, partRole, members[row]);
            item->setIcon(0, svgIcons::svgIcon(p.isHole() ? "hole" : p.name()));
            item->setText(0, QString("#%1 %2").arg(members[row] + 1).arg(p.isHole() ? tr("hole") : tr("area")));
            if(type == part::Polygon)
                fillPoints(item, p);
            else
            {
                const QList<dimension> dimensions = p.dimensions();
                for(int j = 0; j < dimensions.size(); j++)
                    setValue(item, j + 1, dimensions[j]);
            }
        }
    }
    showSelection();
}

void partTree::fillPoints(QTreeWidgetItem *item, const part &p)
{
    if(item->childCount() == 0)
        addNewRow(item, part::Polygon, "node_plus");
    const QList<dimension> dimensions = p.dimensions();
    setRowCount(item, p.points().size(), true);
    for(int k = 0; k < p.points().size(); k++)
    {
        QTreeWidgetItem *point = item->child(k);
        point->setIcon(0, svgIcons::svgIcon("node"));
        point->setText(0, QString::number(k + 1));
        setValue(point, 1, dimensions[2 * k]);
        setValue(point, 2, dimensions[2 * k + 1]);
    }
}

// --------------------------------------------------------------- selection

QTreeWidgetItem *partTree::partItem(int i) const
{
    QTreeWidgetItem *list = topLevelItem(doc->current().parts[i].type());
    int row = 0;
    while(list->child(row)->data(0, partRole).toInt() != i)
        row++;
    return list->child(row);
}

QList<int> partTree::selectedParts() const
{
    QList<int> parts;
    for(QTreeWidgetItem *item : selectedItems())
    {
        if(item->parent() && item->parent()->parent()) // a point
            item = item->parent();
        const QVariant i = item->data(0, partRole);
        if(i.isValid() && !parts.contains(i.toInt()))
            parts.append(i.toInt());
    }
    std::sort(parts.begin(), parts.end());
    return parts;
}

void partTree::showSelection()
{
    if(selectedParts() == doc->selection())
        return;
    const QSignalBlocker blocker(this);
    clearSelection();
    for(const int i : doc->selection())
        partItem(i)->setSelected(true);
    if(doc->selection().isEmpty() || state() == EditingState) // Tab continues from the current number
        return;
    QTreeWidgetItem *last = partItem(doc->selection().last());
    if(!currentItem() || (currentItem() != last && currentItem()->parent() != last))
        setCurrentItem(last, 0, QItemSelectionModel::NoUpdate);
    scrollToItem(last);
}

// ----------------------------------------------------------------- editing

bool partTree::change(int i, const part &p, const QString &text)
{
    if(!p.isValid())
        return false;
    section s = doc->current();
    s.parts[i] = p;
    doc->change(s, text, {i});
    return true;
}

void partTree::write(QTreeWidgetItem *item, int column)
{
    if(isNew(item))
    {
        writeNew(item, column);
        return;
    }
    const bool isPoint = item->parent()->parent();
    const int i = (isPoint ? item->parent() : item)->data(0, partRole).toInt();
    part p = doc->current().parts[i];
    if(column == 0)
    {
        p.setHole(item->text(0) == tr("hole"));
        change(i, p, tr("area or hole"));
    }
    else
    {
        const int k = column - 1 + (isPoint ? 2 * item->parent()->indexOfChild(item) : 0);
        const dimension d = p.dimensions()[k];
        bool ok;
        const double number = fromText(item->text(column), &ok);
        if(ok && (number > 0 || d.kind != dimension::Size))
        {
            p.setDimension(k, toMeters(d, number));
            change(i, p, tr("edit %1").arg(p.name()));
        }
    }
    fill(); // shows the old value again if the new one is not possible
}

// Adds the part or the point as soon as all its numbers are there
void partTree::writeNew(QTreeWidgetItem *row, int column)
{
    const bool isPoint = row->parent()->parent();
    part p = part::standard(isPoint ? part::Polygon : part::Type(indexOfTopLevelItem(row->parent())));
    const QList<dimension> dimensions = p.dimensions();
    const auto numberIn = [&](int j, bool *ok)
    { return toMeters(dimensions[j], fromText(row->text(j + 1), ok)); };

    const QSignalBlocker blocker(this);
    bool ok;
    const double number = numberIn(column - 1, &ok);
    if(!ok || (number <= 0 && dimensions[column - 1].kind == dimension::Size))
        row->setText(column, row->data(column, hintRole).toString());

    QList<double> numbers;
    for(int j = 0; j < dimensions.size(); j++)
    {
        numbers.append(numberIn(j, &ok));
        if(!ok)
            return;
    }
    for(int j = 0; j < dimensions.size(); j++)
        row->setText(j + 1, row->data(j + 1, hintRole).toString());

    if(isPoint)
    {
        const int i = row->parent()->data(0, partRole).toInt();
        p = doc->current().parts[i];
        p.insertPoint(p.points().size(), QPointF(numbers[0], numbers[1]));
        change(i, p, tr("add a point"));
        return;
    }
    for(int j = 0; j < numbers.size(); j++)
        p.setDimension(j, numbers[j]);
    if(p.isValid())
        doc->add({p}, tr("add %1").arg(p.name()));
}

void partTree::editSelection()
{
    if(hasFocus() && isNumber(currentIndex()))
    {
        edit(currentIndex());
        return;
    }
    if(doc->selection().isEmpty())
        return;
    QTreeWidgetItem *item = partItem(doc->selection().first());
    item->parent()->setExpanded(true);
    int column = 3;            // the size is more interesting than the place
    if(item->childCount() > 0) // the points of a polygon
    {
        item->setExpanded(true);
        item = item->child(0);
        column = 1;
    }
    setFocus();
    setCurrentItem(item, column);
    editItem(item, column);
}

QModelIndex partTree::moveCursor(CursorAction action, Qt::KeyboardModifiers modifiers)
{
    if((action != MoveNext && action != MovePrevious) || !currentIndex().isValid())
        return QTreeWidget::moveCursor(action, modifiers);
    QModelIndex i = currentIndex();
    do
    {
        const int column = i.column() + (action == MoveNext ? 1 : -1);
        if(column > 0 && column < columnCount())
            i = i.siblingAtColumn(column);
        else
        {
            i = action == MoveNext ? indexBelow(i) : indexAbove(i);
            i = i.siblingAtColumn(action == MoveNext ? 1 : columnCount() - 1);
        }
    } while(i.isValid() && !isNumber(i));
    return i;
}

void partTree::contextMenuEvent(QContextMenuEvent *e)
{
    QMenu menu(this);
    QTreeWidgetItem *item = itemAt(e->pos());
    if(item && item->parent() && item->parent()->parent() && !isNew(item))
    {
        const int i = item->parent()->data(0, partRole).toInt(), k = item->parent()->indexOfChild(item);
        const part p = doc->current().parts[i];
        menu.addAction(tr("insert a point behind"), this, [=, this]
                       {
                           const QList<QPointF> &points = p.points();
                           part longer = p;
                           longer.insertPoint(k + 1, (points[k] + points[(k + 1) % points.size()]) / 2);
                           change(i, longer, tr("insert a point")); });
        menu.addAction(tr("delete this point"), this, [=, this]
                       {
                           part shorter = p;
                           shorter.removePoint(k);
                           change(i, shorter, tr("delete a point")); });
        menu.addSeparator();
    }
    menu.addActions(actions());
    menu.exec(e->globalPos());
}
