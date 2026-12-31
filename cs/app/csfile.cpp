// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "csfile.h"

#include <QClipboard>
#include <QFileInfo>
#include <QGuiApplication>

#include "coverage.h"

csFile::csFile(const QString &name) :
    programFile(name)
{
    connect(&edited_, &editedSection::changed, this, &csFile::updateWarnings);
    connect(&edited_, &editedSection::changed, this, &csFile::sectionChanged);
    connect(&edited_, &editedSection::selectionChanged, this, &csFile::sectionChanged);
    updateWarnings();
}

void csFile::copy()
{
    QGuiApplication::clipboard()->setText(QString::fromUtf8(edited_.selectionToText()));
}

void csFile::cut()
{
    copy();
    edited_.deleteSelection();
}

void csFile::paste()
{
    edited_.paste(QGuiApplication::clipboard()->text().toUtf8());
}

void csFile::copyForColin()
{
    QGuiApplication::clipboard()->setText(edited_.forColin(path().isEmpty() ? "Colin-cs" : QFileInfo(path()).completeBaseName()));
}

void csFile::selectAll()
{
    QList<int> all;
    for(int i = 0; i < edited_.current().parts.size(); i++)
        all.append(i);
    edited_.select(all);
}

void csFile::setSymmetric(bool section::*axis, bool on, const QString &step)
{
    section s = edited_.current();
    s.*axis = on;
    edited_.change(s, step, edited_.selection());
    view_.zoomAll();
}

void csFile::showSettings()
{
    tree_.refresh();
    emit view_.changed();
    emit settingsShown();
}

void csFile::updateWarnings()
{
    setWarnings(describeMistakes(edited_.current()));
}
