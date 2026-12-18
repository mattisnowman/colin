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

#ifndef UNDO_COMMANDS_H
#define UNDO_COMMANDS_H

#include <QUndoCommand>

#include "wgv_tw.h"

/* The undo commands of the structure, T is wgv_node, wgv_beam, wgv_load, wgv_bls or wgv_cls */

// Changes of the same object with the same id are one undo step, -1 for a step of its own
template <typename T>
int mergeId(const T &, const T &)
{
    return -1;
}
inline int mergeId(const wgv_node &before, const wgv_node &after)
{
    const bool sameBearing = before.hasbearing() ? after.hasbearing() && !(before.bearing() != after.bearing()) : !after.hasbearing();
    return sameBearing ? 1 : -1; // it was only moved
}
inline int mergeId(const wgv_load &before, const wgv_load &after)
{
    if(before.typ() != after.typ())
        return -1;
    if(before.at() != after.at())
        return 2;                                // it was moved
    return before.set() == after.set() ? 3 : -1; // its numbers were changed
}

template <typename T>
class editCommand : public QUndoCommand
{
public:
    editCommand(wgv_tw *tw, const int &index, const T &before, const T &after, const QString &text) :
        QUndoCommand(text), tw(tw), index(index), before(before), after(after)
    {
    }
    void undo() { tw->commandEdit(index, before); }
    void redo() { tw->commandEdit(index, after); }
    int id() const { return mergeId(before, after); }
    bool mergeWith(const QUndoCommand *other)
    {
        const editCommand *next = static_cast<const editCommand *>(other); // it has the same id
        if(next->index != index)
            return false;
        after = next->after;
        return true;
    }

private:
    wgv_tw *tw;
    int index;
    T before, after;
};

// adds an object or removes it, that is the same the other way round
template <typename T>
class insertCommand : public QUndoCommand
{
public:
    insertCommand(wgv_tw *tw, const int &index, const T &object, const bool &add, const QString &text) :
        QUndoCommand(text), tw(tw), index(index), object(object), add(add)
    {
    }
    void undo() { insert(!add); }
    void redo() { insert(add); }

private:
    void insert(const bool &on)
    {
        if(on)
            tw->commandInsert(index, object);
        else
            tw->commandRemove(index, object);
    }

    wgv_tw *tw;
    int index;
    T object;
    bool add;
};

#endif // UNDO_COMMANDS_H
