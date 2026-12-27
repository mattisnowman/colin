// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "document.h"
#include "undocommandmaker.h"
#include "xmlreader.h"
#include "xmlwriter.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

document::document(const QString &name) :
    name_(name)
{
    new UndoCommander(&structure_, &undo, &structure_);
    QObject::connect(&structure_, &Structure::beginS, &undo, &QUndoStack::beginMacro);
    QObject::connect(&structure_, &Structure::endS, &undo, &QUndoStack::endMacro);

    // the file contains the materials and cross sections of its beams
    QObject::connect(&LIB, &Library::materialEdited, &undo, [this](int edited)
                     { changeIfUsed(edited, &Beam::materialI); });
    QObject::connect(&LIB, &Library::crossSectionEdited, &undo, [this](int edited)
                     { changeIfUsed(edited, &Beam::crossSectionI); });
}

bool document::open(const QString &path)
{
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly | QIODevice::Text) || !XmlReader(&structure_).read(&f))
        return false;
    setPath(path);
    return true;
}

bool document::save(const QString &path)
{
    QSaveFile f(path); // the old file stays if this fails
    f.setDirectWriteFallback(true); // for folders where no new file is allowed
    if(!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    XmlWriter Xw(&f);
    Xw.writeTw(structure_);
    if(!f.commit())
        return false;
    setPath(path);
    undo.setClean();
    return true;
}

void document::changeIfUsed(int edited, const int &(Beam::*index)() const)
{
    for(int i = 0; i < structure_.beam_n(); i++)
        if((structure_.beam(i).*index)() == edited)
            undo.resetClean();
}

void document::setPath(const QString &path)
{
    path_ = path;
    name_ = QFileInfo(path).fileName();
}
