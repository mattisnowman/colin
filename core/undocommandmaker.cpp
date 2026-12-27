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

#include "undocommandmaker.h"
#include "undo_commands.h"

// the names in the list of undo steps
static QString name(const Node &, const int &i)
{
    return UndoCommander::tr("node %1").arg(i);
}
static QString name(const Beam &, const int &i)
{
    return UndoCommander::tr("beam %1").arg(i);
}
static QString name(const Load &, const int &i)
{
    return UndoCommander::tr("load %1").arg(i);
}
static QString name(const LoadSet &b, const int &)
{
    return UndoCommander::tr("load set %1").arg(b.name());
}
static QString name(const Combination &c, const int &)
{
    return UndoCommander::tr("load combination %1").arg(c.name());
}

UndoCommander::UndoCommander(Structure *tw, QUndoStack *us, QObject *parent) :
    QObject(parent), t(tw), stack(us)
{
    listen<Node>(&Structure::nodes);
    listen(&Structure::beams);
    listen(&Structure::loads);
    listen(&Structure::loadSets);
    listen(&Structure::combinations);
}

template <typename T>
void UndoCommander::listen(QList<T> Structure::*objects)
{
    connect(t, qOverload<const int &, const T &>(&Structure::edited), this, [=, this](const int &i, const T &after)
            {
                const T &before = (t->*objects).at(i);
                stack->push(new editCommand<T>(t, i, before, after, tr("edit %1").arg(name(before, i)))); });
    connect(t, qOverload<const T &>(&Structure::appended), this, [=, this](const T &object)
            {
                const int i = (t->*objects).size();
                stack->push(new insertCommand<T>(t, i, object, true, tr("add %1").arg(name(object, i)))); });
    connect(t, qOverload<const int &, const T &>(&Structure::removed), this, [=, this](const int &i, const T &object)
            { stack->push(new insertCommand<T>(t, i, object, false, tr("remove %1").arg(name(object, i)))); });
}
