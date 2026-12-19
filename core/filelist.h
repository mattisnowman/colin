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

/***************************************
 * singleton for a list of open files  *
 ***************************************/

#ifndef FILELIST_H
#define FILELIST_H

#include <QObject>
#include <QList>
#include <QUndoGroup>
#include <QPair>

#include "wgv_tw.h"
#include "undocommandmaker.h"
#include "xmlwriter.h" // save
#include "xmlreader.h" // open

struct cfile
{
    wgv_tw *tw;
    QString filename;
    QString filepath;
};

class filelist : public QObject
{
    Q_OBJECT

public:
    // tabs without a file, also values of currentIndex()
    enum Page
    {
        StartPage = -1, // only visible while it is the current one
        SettingsPage = -2,
        LibraryPage = -3
    };

    static filelist &instance()
    {
        if(!instance_)
            instance_ = new filelist();
        return *instance_;
    }

    wgv_tw *currentFile();
    wgv_tw *file(const int &i) const { return files.at(i).tw; }
    const int &currentIndex() const;
    QString filename(const int &i) const;
    QString filepath(const int &i) const;

    void append(wgv_tw *f, QString name = "", QString path = "");

    void removeAt(int i);

    int filecount() const;
    QList<int> tabs() const; // the indexes of the files and the open pages, in the order of the tab bar

    QUndoGroup *undoGroup() { return g; }
    bool isChanged(const int &i) const { return !stacks.at(i)->isClean(); } // since it was saved

    QString recUsedFileName(const int &i) const;
    void removeRecUsedFile(const int &i);

signals:
    void currentChanged(wgv_tw *);
    void currentChanged(int i);
    void deleteSWid();
    void recUsedCanged();
    void fileClosed();

public slots:
    void changeCurrentTo(wgv_tw *f);
    void changeCurrentTo(int i);

    void showNew() { changeCurrentTo(StartPage); }
    void showSettings() { showPage(SettingsPage); }
    void showLibrary() { showPage(LibraryPage); }

    void nextTab() { changeTab(1); }
    void previousTab() { changeTab(-1); }

    bool openT(const QString &url);
    bool save(const int &i);
    bool saveAs(const int &i, const QString &url);

    void saveSettings();

private slots:
    void beginSkript(const QString &text) const { g->activeStack()->beginMacro(text); }
    void endSkript() const { g->activeStack()->endMacro(); }

private:
    Q_DISABLE_COPY(filelist)
    filelist() :
        QObject()
    {
        current_ = StartPage;
        newfilecount = 0;
        g = new QUndoGroup(this);
        loadRecUsed();
    }
    void showPage(const Page &page);
    void changeTab(const int &step);
    void loadRecUsed();
    void appendtoRecUsed(const QString &url);

    QList<cfile> files;
    QList<QUndoStack *> stacks;
    QStringList recUsed;
    QUndoGroup *g;
    QList<int> pages; // without the start page
    int current_;
    int newfilecount;

    static filelist *instance_;
};

#endif // FILELIST_H
