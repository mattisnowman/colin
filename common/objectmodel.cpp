// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "objectmodel.h"

#include <QFontMetrics>
#include <QGuiApplication>
#include <QPalette>

#include "drawing.h"
#include "svgicons.h"

objectModel::objectModel()
{
    pause.setSingleShot(true);
    connect(&pause, &QTimer::timeout, this, &objectModel::refresh);
}

QColor objectModel::selectedRow() const
{
    return paleColor(selectionColor(), QGuiApplication::palette().color(QPalette::Base));
}

QHash<int, QByteArray> objectModel::roleNames() const
{
    return {{Cells, "cells"}, {Depth, "depth"}, {HasParts, "hasParts"}, {IsOpen, "isOpen"}, {IsSelected, "isSelected"}};
}

void objectModel::addList(objectList *l)
{
    lists.emplace_back(l);
    openLists.append(true);
    openObjects.append(QList<bool>(l->count(), l->isOpen()));
}

void objectModel::insertObject(int list, int i)
{
    openObjects[list].insert(i, lists[list]->isOpen());
    refreshLater();
}

void objectModel::removeObject(int list, int i)
{
    openObjects[list].removeAt(i);
    refreshLater();
}

void objectModel::fitCounts()
{
    for(int list = 0; list < int(lists.size()); list++)
        openObjects[list].resize(lists[list]->count());
    refreshLater();
}

bool objectModel::hasParts(const row &r) const
{
    if(r.object < 0)
        return true;
    const objectList &l = *lists[r.list];
    return r.part < 0 && r.object < l.count() && l.partCount(r.object) > 0;
}

// Only the rows between the first and the last difference are replaced, the view keeps its place
void objectModel::refresh()
{
    pause.stop();
    QList<row> now;
    for(int list = 0; list < int(lists.size()); list++)
    {
        now.append({list, -1, -1});
        const objectList &l = *lists[list];
        for(int i = 0; openLists[list] && i <= l.count(); i++)
        {
            if(!l.isShown(i))
                continue;
            now.append({list, i, -1});
            if(l.isNew(i) || !openObjects[list].value(i))
                continue;
            for(int part = 0; part < l.partCount(i); part++)
                now.append({list, i, part});
        }
    }

    const int common = qMin(rows.size(), now.size());
    int before = 0, behind = 0;
    while(before < common && rows[before] == now[before])
        before++;
    while(behind < common - before && rows[rows.size() - 1 - behind] == now[now.size() - 1 - behind])
        behind++;
    if(rows.size() > before + behind)
    {
        beginRemoveRows({}, before, rows.size() - behind - 1);
        rows.remove(before, rows.size() - behind - before);
        endRemoveRows();
    }
    if(now.size() > rows.size())
    {
        beginInsertRows({}, before, now.size() - behind - 1);
        rows = now;
        endInsertRows();
    }
    measure();
    emit dataChanged(index(0), index(rows.size() - 1));
}

// also of the rows that are scrolled away, the columns would jump otherwise
void objectModel::measure()
{
    const QFontMetrics metrics(QGuiApplication::font());
    int first = 0, title = 0;
    for(const row &r : std::as_const(rows))
        first = qMax(first, indent * depth(r) + metrics.horizontalAdvance(shownText(r, 0)));
    for(const auto &l : lists)
        for(const QString &t : l->titles().mid(1))
            title = qMax(title, metrics.horizontalAdvance(t));
    firstWidth_ = first + indent + svgIcons::iconSize().width() + 14; // with the arrow and the icon
    titleWidth_ = title + 8;
    emit widthsChanged();
}

QString objectModel::shownText(const row &r, int column) const
{
    const objectList &l = *lists[r.list];
    return r.object < 0 ? l.titles().value(column) : l.text(r.object, r.part, column);
}

treeCell objectModel::cell(const QPoint &c) const
{
    if(c.y() < 0 || c.y() >= rows.size())
        return {};
    const row &r = rows[c.y()];
    const objectList &l = *lists[r.list];
    if(r.object >= 0)
        return l.cell(r.object, r.part, c.x());
    return {.text = l.titles().value(c.x()), .icon = c.x() == 0 ? l.icon() : QString()};
}

QVariant objectModel::data(const QModelIndex &index, int role) const
{
    const row &r = rows[index.row()];
    switch(role)
    {
    case Cells:
    {
        QVariantList cells;
        for(int column = 0; column < columns; column++)
        {
            const treeCell c = cell({column, index.row()});
            cells.append(QVariantMap{
                {"text", shownText(r, column)},
                {"isHint", c.text.isEmpty() && !c.hint.isEmpty()},
                {"bold", c.bold},
                {"icon", c.icon},
                {"hasCheck", c.checked.has_value()},
                {"checked", c.checked.value_or(false)},
            });
        }
        return cells;
    }
    case Depth:
        return depth(r);
    case HasParts:
        return hasParts(r);
    case IsOpen:
        return isOpen(index.row());
    case IsSelected:
        return r.object >= 0 && isSelected(r);
    default:
        return {};
    }
}

bool objectModel::isOpen(int i) const
{
    const row &r = rows[i];
    return r.object < 0 ? openLists[r.list] : r.part < 0 && openObjects[r.list].value(r.object);
}

void objectModel::toggle(int i)
{
    const row &r = rows[i];
    if(!hasParts(r))
        return;
    bool &open = r.object < 0 ? openLists[r.list] : openObjects[r.list][r.object];
    open = !open;
    refresh();
}

void objectModel::select(int i, int modifiers)
{
    QList<row> selected;
    if(modifiers & (Qt::ShiftModifier | Qt::ControlModifier))
        for(const row &r : std::as_const(rows))
            if(r.object >= 0 && isSelected(r))
                selected.append(r);
    if(modifiers & Qt::ShiftModifier)
        for(int j = qMin(anchor, i); j <= qMin(qMax(anchor, i), int(rows.size()) - 1); j++)
        {
            if(rows[j].object >= 0 && !selected.contains(rows[j]))
                selected.append(rows[j]);
        }
    else if(rows[i].object >= 0 && !selected.removeOne(rows[i]))
        selected.append(rows[i]);
    if(!(modifiers & Qt::ShiftModifier))
        anchor = i;
    setSelection(selected);
}

QString objectModel::text(const QPoint &c) const
{
    return cell(c).text;
}

bool objectModel::isEditable(const QPoint &c) const
{
    return cell(c).editable;
}

QVariantMap objectModel::choices(const QPoint &c) const
{
    const treeCell shown = cell(c);
    QVariantList all;
    for(const QString &name : shown.choices)
        all.append(QVariantMap{{"name", name}, {"icon", shown.choiceIcon ? shown.choiceIcon(name) : QString()}});
    return {{"all", all}, {"otherText", shown.otherText}, {"current", shown.choices.indexOf(shown.text)}};
}

QPoint objectModel::enter(const QPoint &c, const QString &text)
{
    row r = rows.value(c.y(), {-1, -1, -1});
    if(r.object < 0 || !cell(c).editable || cell(c).text == text)
        return c;
    objectList &l = *lists[r.list];
    const bool isNew = r.part < 0 && l.isNew(r.object);
    l.enter(r.object, r.part, c.x(), text);
    refresh();
    // the row that adds an object is behind the new one now
    if(isNew)
        r.object = l.count();
    return {c.x(), int(rows.indexOf(r))};
}

void objectModel::check(int i, bool on)
{
    lists[rows[i].list]->check(rows[i].object, on);
}

QPoint objectModel::next(const QPoint &from, bool forward) const
{
    QPoint c = from;
    do
    {
        c.rx() += forward ? 1 : -1;
        if(c.x() >= 0 && c.x() < columns)
            continue;
        const row &r = rows[c.y()];
        const bool stays = forward && r.object >= 0 && r.part < 0 && lists[r.list]->isNew(r.object);
        if(!stays)
            c.ry() += forward ? 1 : -1;
        c.rx() = forward ? 0 : columns - 1;
    } while(c != from && c.y() >= 0 && c.y() < rows.size() && !cell(c).editable);
    return c;
}

int objectModel::firstSelected() const
{
    for(int i = 0; i < rows.size(); i++)
        if(rows[i].object >= 0 && isSelected(rows[i]))
            return i;
    return -1;
}

QPoint objectModel::firstOfSelection()
{
    openLists.fill(true);
    refresh();
    const int i = firstSelected();
    if(i < 0)
        return {0, -1};
    if(!cell({1, i}).editable && hasParts(rows[i]) && !isOpen(i)) // its parts have the values
        toggle(i);
    return next({0, i}, true);
}
