// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <QUndoStack>

#include "startedobject.h"
#include "structure.h"

/* An open file: the structure, its undo stack, what is just drawn and where it is saved */
class document
{
public:
    explicit document(const QString &name = QString());
    ~document() { undo.disconnect(); } // it would send signals while it is destroyed

    Structure *structure() { return &structure_; }
    QUndoStack *undoStack() { return &undo; }
    startedObject *started() { return &started_; }
    const QString &name() const { return name_; }
    const QString &path() const { return path_; }                       // empty if there is no file yet
    bool isChanged() const { return !undo.isClean(); }                  // since it was saved
    bool isNew() const { return path_.isEmpty() && undo.count() == 0; } // nothing was opened, saved or drawn

    bool open(const QString &path);
    bool save(const QString &path);

private:
    void setPath(const QString &path);
    void changeIfUsed(int edited, const int &(Beam::*index)() const); // in the library

    QUndoStack undo;
    Structure structure_{&undo};
    startedObject started_{&structure_};
    QString name_, path_;
};

#endif // DOCUMENT_H
