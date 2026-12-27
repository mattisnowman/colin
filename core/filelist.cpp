// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "filelist.h"

#include <QFileInfo>
#include <QSettings>

filelist *filelist::instance_ = NULL;

filelist::filelist()
{
    QSettings settings("clazzes.org", "Colin");
    recUsed = settings.value("recentFileList").toStringList();
    recUsed.removeIf([](const QString &s)
                     { return !QFileInfo::exists(s); });
}

void filelist::setCurrent(document *file)
{
    current = file;
    g.setActiveStack(file ? file->undoStack() : nullptr);
}

void filelist::addRecentFile(const QString &path)
{
    recUsed.removeAll(path);
    recUsed.prepend(path);
    while(recUsed.size() > 20)
        recUsed.removeLast();
}

void filelist::saveSettings() const
{
    QSettings settings("clazzes.org", "Colin");

    settings.setValue("recentFileList", QVariant(recUsed));
}
