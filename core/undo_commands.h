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

#include "structure.h"

/* The undo commands of the structure, T is Node, Beam, Load, LoadSet or Combination */

template <typename T>
class editCommand : public QUndoCommand
{
public:
    editCommand(Structure *tw, const int &index, const T &before, const T &after, const QString &text) :
        QUndoCommand(text), tw(tw), index(index), move(tw->currentMove()), before(before), after(after)
    {
    }
    void undo() { tw->commandEdit(index, before); }
    void redo() { tw->commandEdit(index, after); }
    int id() const { return 1; } // Qt only calls mergeWith() with one
    bool mergeWith(const QUndoCommand *other)
    {
        // moving an object with the mouse is one undo step
        const editCommand *next = dynamic_cast<const editCommand *>(other);
        if(!next || next->index != index || next->move != move || move == 0)
            return false;
        after = next->after;
        return true;
    }

private:
    Structure *tw;
    int index;
    int move;
    T before, after;
};

// adds an object or removes it, that is the same the other way round
template <typename T>
class insertCommand : public QUndoCommand
{
public:
    insertCommand(Structure *tw, const int &index, const T &object, const bool &add, const QString &text) :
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

    Structure *tw;
    int index;
    T object;
    bool add;
};

#endif // UNDO_COMMANDS_H
