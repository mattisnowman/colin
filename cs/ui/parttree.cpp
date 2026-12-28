// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "parttree.h"

#include <QContextMenuEvent>
#include <QMenu>
#include <QSignalBlocker>
#include <cmath>

#include "colors.h"
#include "svgicons.h"

static const QList<part::Type> types = {part::Rectangle, part::Circle, part::Sector, part::Polygon};

// The value on the screen. Turned corners have endless decimals
static QString shownText(const dimension &d, const unit &lengthUnit)
{
    return editText(d.kind == dimension::Angle ? std::round(d.value * 1e3) / 1e3 : std::round(d.value * 1e6) / 1e6 * lengthUnit.factor);
}

// NaN after a wrong input
static double toValue(const dimension &d, const QString &text, const unit &lengthUnit)
{
    bool ok;
    const double number = fromText(text, &ok);
    if(!ok || (number <= 0 && d.kind == dimension::Size))
        return qQNaN();
    return d.kind == dimension::Angle ? number : number / lengthUnit.factor;
}

/* Each list has a row for every part, so that all have the same numbers, but only shows its shape.
 * The rows below a polygon are its points, the last one adds a point */
class partTree::partRow : public treeRow
{
public:
    partRow(const partTree *tree, part::Type type) :
        tree(tree), type(type) { clearDraft(); }
    int partCount() const override { return type == part::Polygon && object() ? object()->points().size() + 1 : 0; }
    bool isShown() const override { return object() ? object()->type() == type : type != part::Polygon; } // it is drawn
    int mainColumn() const override { return object() ? 3 : 1; }                                          // the size

protected:
    int shownNumber() const override { return number() + 1; }

    treeCell cell(int point, int column) const override
    {
        if(!isShown()) // Qt also searches in the hidden ones
            return {};
        const bool isPolygon = type == part::Polygon;
        if(object() && point < 0 && column == 0)
            return {.text = object()->isHole() ? tr("hole") : tr("area"), .icon = svgIcons::svgIcon(object()->isHole() ? "hole" : object()->name()), .editable = true, .choices = {tr("area"), tr("hole")}};
        if(column == 0)
        {
            const bool exists = object() && point < object()->points().size();
            return {.text = exists ? QString::number(point + 1) : QString(), .icon = svgIcons::svgIcon((isPolygon ? "point" : part::name(type)) + (exists ? "" : "_plus"))};
        }
        if((isPolygon && point < 0) || column > draft.size())
            return {};
        if(adds(point))
        {
            const dimension &d = draft[column - 1];
            return {.text = qIsNaN(d.value) ? QString() : shownText(d, tree->lengthUnit), .hint = isUpright(d) ? "0" : d.name, .editable = true};
        }
        return {.text = shownText(object()->dimensions()[index(point, column)], tree->lengthUnit), .editable = true};
    }

    void enter(int point, int column, const QString &text) override
    {
        if(adds(point))
        {
            draft[column - 1].value = toValue(draft[column - 1], text, tree->lengthUnit);
            addDraft();
            return;
        }
        part p = *object();
        if(column == 0)
        {
            p.setHole(text == tr("hole"));
            tree->change(number(), p, tr("area or hole"));
            return;
        }
        const int k = index(point, column);
        const double value = toValue(p.dimensions()[k], text, tree->lengthUnit);
        if(qIsNaN(value))
            return;
        p.setDimension(k, value);
        tree->change(number(), p, tr("edit %1").arg(p.name()));
    }

private:
    const part *object() const // nullptr in the row that adds one
    {
        const QList<part> &parts = tree->doc->current().parts;
        return number() < parts.size() ? &parts[number()] : nullptr;
    }
    bool adds(int point) const { return !object() || point == object()->points().size(); }
    static int index(int point, int column) { return 2 * qMax(0, point) + column - 1; }                        // of the dimension
    bool isUpright(const dimension &d) const { return type == part::Rectangle && d.kind == dimension::Angle; } // if nothing else is entered

    void clearDraft()
    {
        draft = part::standard(type).dimensions();
        for(dimension &d : draft)
            d.value = qQNaN();
    }

    // as soon as all its numbers are there
    void addDraft()
    {
        QList<double> values;
        for(const dimension &d : draft)
        {
            if(qIsNaN(d.value) && !isUpright(d))
                return;
            values.append(qIsNaN(d.value) ? 0 : d.value);
        }
        clearDraft();
        part p = object() ? *object() : part::standard(type);
        if(object())
        {
            p.insertPoint(p.points().size(), QPointF(values[0], values[1]));
            tree->change(number(), p, tr("add a point"));
            return;
        }
        for(int j = 0; j < values.size(); j++)
            p.setDimension(j, values[j]);
        if(p.isValid())
            tree->doc->add({p}, tr("add %1").arg(p.name()));
    }

    const partTree *tree;
    const part::Type type;
    QList<dimension> draft; // of a new part or point
};

partTree::partTree(document *doc, QWidget *parent) :
    objectTree(parent), doc(doc), lengthUnit(unit::all().first())
{
    for(const part::Type type : types)
        addList(svgIcons::svgIcon(part::name(type)), new partRow(this, type))->setText(0, part::name(type) + "s");
    setUnit(lengthUnit);

    connect(doc, &document::changed, this, &partTree::refresh);
    connect(doc, &document::selectionChanged, this, &partTree::showSelection);
    connect(this, &QTreeWidget::itemSelectionChanged, this, [this]
            { this->doc->select(selectedParts()); });
}

QColor partTree::selectionColor() const
{
    return colors::current().selection;
}

void partTree::setUnit(const unit &u)
{
    lengthUnit = u;
    for(const part::Type type : types)
    {
        const QList<dimension> dimensions = part::standard(type).dimensions();
        for(int j = 0; j < dimensions.size(); j++)
            topLevelItem(type)->setText(j + 1, dimensions[j].name + (dimensions[j].kind == dimension::Angle ? "[°]" : "[" + u.name + "]"));
    }
    fitTitles();
    refresh();
}

void partTree::refresh()
{
    const QSignalBlocker blocker(this);
    const int count = doc->current().parts.size();
    for(const part::Type type : types)
    {
        QTreeWidgetItem *list = topLevelItem(type);
        while(list->childCount() - 1 > count)
            deleteRow(list->child(list->childCount() - 2)); // the last one adds a part
        while(list->childCount() - 1 < count)
            insertRow(list, list->childCount() - 1, new partRow(this, type));
        for(int i = 0; i < count; i++)
            updateRow(static_cast<partRow *>(list->child(i)));
    }
    showSelection();
}

void partTree::change(int i, const part &p, const QString &text) const
{
    if(!p.isValid())
        return;
    section s = doc->current();
    s.parts[i] = p;
    doc->change(s, text, {i});
}

QList<int> partTree::selectedParts() const
{
    QList<int> parts;
    for(QTreeWidgetItem *item : selectedItems())
    {
        if(item->parent() && item->parent()->parent()) // a point
            item = item->parent();
        const int i = item->parent() ? item->parent()->indexOfChild(item) : -1; // not the titles
        if(i >= 0 && i < doc->current().parts.size() && !parts.contains(i))
            parts.append(i);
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
    {
        QTreeWidgetItem *row = topLevelItem(doc->current().parts[i].type())->child(i);
        row->setSelected(true);
        if(state() != EditingState)
            scrollToItem(row);
    }
}

void partTree::contextMenuEvent(QContextMenuEvent *e)
{
    QMenu menu(this);
    QTreeWidgetItem *item = itemAt(e->pos());
    const bool isPoint = item && item->parent() && item->parent()->parent();
    if(isPoint && item->parent()->indexOfChild(item) < item->parent()->childCount() - 1)
    {
        const int i = item->parent()->parent()->indexOfChild(item->parent()), k = item->parent()->indexOfChild(item);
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
