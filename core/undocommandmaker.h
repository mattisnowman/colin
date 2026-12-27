// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
