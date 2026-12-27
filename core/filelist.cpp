// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "filelist.h"

#include <QFileInfo>
#include <QSettings>

#include <algorithm>

filelist *filelist::instance_ = NULL;

Structure *filelist::currentFile()
{
    if(current_ < 0)
        return NULL;
    return files.at(current_)->structure();
}

const int &filelist::currentIndex() const
{
    return current_;
}

void filelist::append(document *f)
{
    files.append(f);
    g->addStack(f->undoStack());
    changeCurrentTo(files.size() - 1);
}

void filelist::removeAt(int i)
{
    if(i < 0)
    {
        pages.removeOne(i);
        changeCurrentTo(current_ == i ? files.size() - 1 : current_);
    }
    else
    {
        if(filecount() == 1)
            newFile();
        document *closed = files.takeAt(i);
        // the current tab stays, its index can change. The one before follows if it is closed itself
        changeCurrentTo(current_ > i || (current_ == i && i > 0) ? current_ - 1 : current_);
        delete closed;
    }

    emit fileClosed();
}

int filelist::filecount() const
{
    return files.size();
}

bool filelist::onlyNewFiles() const
{
    return std::all_of(files.begin(), files.end(), [](const document *f)
                       { return f->isNew(); });
}

void filelist::changeCurrentTo(int i)
{
    current_ = i;

    emit currentChanged(i > -1 ? files.at(i)->structure() : nullptr);
    emit currentChanged(i);

    if(i > -1)
    {
        g->setActiveStack(files.at(i)->undoStack());
    }
    else
    {
        g->setActiveStack(NULL);
    }
}

void filelist::showPage(const Page &page)
{
    if(!pages.contains(page))
        pages.append(page);
    changeCurrentTo(page);
}

QList<int> filelist::tabs() const
{
    QList<int> all;
    for(int i = 0; i < files.size(); i++)
        all.append(i);
    all.append(pages);
    return all;
}

void filelist::changeTab(const int &step)
{
    const QList<int> all = tabs();
    changeCurrentTo(all.at((all.indexOf(current_) + step + all.size()) % all.size()));
}

bool filelist::openT(const QString &url)
{
    for(int i = 0; i < files.size(); i++)
    {
        if(files.at(i)->path() == url)
        {
            changeCurrentTo(i);
            return true;
        }
    }

    document *f = new document();
    if(!f->open(url))
    {
        delete f;
        return false;
    }
    const bool replace = filecount() == 1 && onlyNewFiles(); // e.g. the file of the program start
    append(f);
    if(replace)
        removeAt(0);
    appendtoRecUsed(url);
    return true;
}

bool filelist::saveAs(const int &i, const QString &url)
{
    if(!files.at(i)->save(url))
        return false;
    appendtoRecUsed(url);
    return true;
}

void filelist::loadRecUsed()
{
    QSettings settings("clazzes.org", "Colin");

    recUsed.clear();
    recUsed = settings.value("recentFileList").toStringList();

    foreach(QString s, recUsed)
    {
        if(!QFileInfo(s).exists())
            recUsed.removeAll(s);
    }
}

void filelist::appendtoRecUsed(const QString &url)
{
    recUsed.removeAll(url);
    recUsed.prepend(url);
    while(recUsed.size() > 20)
        recUsed.removeLast();
    emit recUsedCanged();
}

void filelist::saveSettings()
{
    QSettings settings("clazzes.org", "Colin");

    settings.setValue("recentFileList", QVariant(recUsed));
}
