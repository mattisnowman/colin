// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

/***************************************
 * singleton for a list of open files  *
 ***************************************/

#ifndef FILELIST_H
#define FILELIST_H

#include <QObject>
#include <QList>
#include <QUndoGroup>

#include "document.h"

class filelist : public QObject
{
    Q_OBJECT

public:
    // tabs without a file, also values of currentIndex()
    enum Page
    {
        SettingsPage = -2,
        LibraryPage = -3
    };

    static filelist &instance()
    {
        if(!instance_)
            instance_ = new filelist();
        return *instance_;
    }

    Structure *currentFile();
    document *file(const int &i) const { return files.at(i); }
    const int &currentIndex() const;

    void removeAt(int i);

    int filecount() const;
    QList<int> tabs() const; // the indexes of the files and the open pages, in the order of the tab bar

    QUndoGroup *undoGroup() { return g; }
    bool onlyNewFiles() const;

    const QStringList &recentFiles() const { return recUsed; }

signals:
    void currentChanged(Structure *);
    void currentChanged(int i);
    void recUsedCanged();
    void fileClosed();

public slots:
    void changeCurrentTo(int i);

    void newFile() { append(new document(tr("untitled") + QString("_%1.xcs").arg(newfilecount++))); }
    void showSettings() { showPage(SettingsPage); }
    void showLibrary() { showPage(LibraryPage); }

    void nextTab() { changeTab(1); }
    void previousTab() { changeTab(-1); }

    bool openT(const QString &url);
    bool saveAs(const int &i, const QString &url);

    void saveSettings();

private:
    Q_DISABLE_COPY(filelist)
    filelist() :
        QObject()
    {
        current_ = -1; // until the first file is appended, after that there is always one
        newfilecount = 0;
        g = new QUndoGroup(this);
        loadRecUsed();
    }
    void append(document *f);
    void showPage(const Page &page);
    void changeTab(const int &step);
    void loadRecUsed();
    void appendtoRecUsed(const QString &url);

    QList<document *> files;
    QStringList recUsed;
    QUndoGroup *g;
    QList<int> pages;
    int current_;
    int newfilecount;

    static filelist *instance_;
};

#endif // FILELIST_H
