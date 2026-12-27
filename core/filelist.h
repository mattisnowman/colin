// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FILELIST_H
#define FILELIST_H

#include <QUndoGroup>

#include "document.h"

/* The current file and the recently used ones */
class filelist
{
public:
    static filelist &instance()
    {
        if(!instance_)
            instance_ = new filelist();
        return *instance_;
    }

    Structure *currentFile() const { return current ? current->structure() : nullptr; }
    void setCurrent(document *file); // 0 for the settings and the library

    QUndoGroup *undoGroup() { return &g; }

    const QStringList &recentFiles() const { return recUsed; }
    void addRecentFile(const QString &path);

    void saveSettings() const;

private:
    Q_DISABLE_COPY(filelist)
    filelist();

    document *current = nullptr;
    QStringList recUsed;
    QUndoGroup g;

    static filelist *instance_;
};

#endif // FILELIST_H
