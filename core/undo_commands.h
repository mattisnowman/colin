// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
        QUndoCommand(text), tw(tw), index(index), before(before), after(after)
    {
    }
    void undo() { tw->commandEdit(index, before); }
    void redo() { tw->commandEdit(index, after); }
    int id() const { return 1; } // Qt only calls mergeWith() with one
    bool mergeWith(const QUndoCommand *other)
    {
        // while an object is moved with the mouse only its last position counts
        const editCommand *next = dynamic_cast<const editCommand *>(other);
        if(!next || next->index != index || !tw->isMoving())
            return false;
        after = next->after;
        return true;
    }

private:
    Structure *tw;
    int index;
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

class secondOrderCommand : public QUndoCommand
{
public:
    secondOrderCommand(Structure *tw, const bool &on, const QString &text) :
        QUndoCommand(text), tw(tw), on(on)
    {
    }
    void undo() { tw->commandSecondOrder(!on); }
    void redo() { tw->commandSecondOrder(on); }

private:
    Structure *tw;
    bool on;
};

#endif // UNDO_COMMANDS_H
