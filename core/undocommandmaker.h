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

#ifndef UNDOCOMMANDER_H
#define UNDOCOMMANDER_H

#include <QObject>
#include <QUndoStack>

#include "structure.h"

/* Puts an undo command on the stack for every change of the structure */
class UndoCommander : public QObject
{
    Q_OBJECT
public:
    UndoCommander(Structure *tw, QUndoStack *us, QObject *parent = 0);

private:
    template <typename T>
    void listen(QList<T> Structure::*objects);

    Structure *t;
    QUndoStack *stack;
};

#endif // UNDOCOMMANDER_H
