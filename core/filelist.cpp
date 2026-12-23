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

#include "filelist.h"
#include "undocommandmaker.h"
#include "xmlreader.h"
#include "xmlwriter.h"

#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

filelist *filelist::instance_ = NULL;

wgv_tw *filelist::currentFile()
{
    if(current_ < 0)
        return NULL;
    return files.at(current_).tw;
}

const int &filelist::currentIndex() const
{
    return current_;
}

QString filelist::filename(const int &i) const
{
    return files.at(i).filename;
}

QString filelist::filepath(const int &i) const
{
    return files.at(i).filepath;
}

void filelist::append(wgv_tw *f, QString name, QString path)
{
    if(name == "")
        name = QString(tr("untitled") + "_%1.xcs").arg(newfilecount++);

    cfile c = {f, name, path};
    files.append(c);
    QUndoStack *us = new QUndoStack(g);
    stacks.append(us);
    new UndoCommander(f, us, f);

    connect(f, SIGNAL(beginS(QString)),
                      this, SLOT(beginSkript(QString)));

    connect(f, SIGNAL(endS()),
                      this, SLOT(endSkript()));

    g->addStack(us);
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
        wgv_tw *tw = files.takeAt(i).tw;
        QUndoStack *stack = stacks.takeAt(i);
        // the current tab stays, its index can change. The one before follows if it is closed itself
        changeCurrentTo(current_ > i || (current_ == i && i > 0) ? current_ - 1 : current_);
        delete tw;
        g->removeStack(stack);
    }

    emit fileClosed();
}

int filelist::filecount() const
{
    return files.size();
}

bool filelist::onlyNewFiles() const
{
    for(int i = 0; i < files.size(); i++)
    {
        if(!files.at(i).filepath.isEmpty() || stacks.at(i)->count() > 0)
            return false;
    }
    return true;
}

void filelist::changeCurrentTo(wgv_tw *f)
{
    for(int i = 0; i < files.size(); i++)
    {
        if(files.at(i).tw == f)
        {
            changeCurrentTo(i);
            return;
        }
    }
}

void filelist::changeCurrentTo(int i)
{
    current_ = i;

    emit currentChanged(i > -1 ? files.at(i).tw : static_cast<wgv_tw *>(0));
    emit currentChanged(i);

    if(i > -1)
    {
        g->setActiveStack(stacks.at(i));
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
    QFile f(url);
    if(!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;
    foreach(cfile file, files)
    {
        if(file.filepath == url)
        {
            this->changeCurrentTo(file.tw);
            return false;
        }
    }

    wgv_tw *tw = new wgv_tw();

    XmlReader Xr(tw);

    if(Xr.read(&f))
    {
        const bool replace = filecount() == 1 && onlyNewFiles(); // e.g. the file of the program start
        this->append(tw, QFileInfo(url).fileName(), url);
        if(replace)
            removeAt(0);
    }
    else
    {
        delete tw;
        return false;
    }

    appendtoRecUsed(url);
    return true;
}

bool filelist::save(const int &i)
{
    return saveAs(i, files.at(i).filepath);
}

bool filelist::saveAs(const int &i, const QString &url)
{
    QSaveFile f(url); // the old file stays if this fails
    f.setDirectWriteFallback(true); // for folders where no new file is allowed
    if(!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;
    XmlWriter Xw(&f);
    Xw.writeTw(*files.at(i).tw);
    if(!f.commit())
        return false;

    files[i].filepath = url;
    files[i].filename = QFileInfo(url).fileName();
    stacks.at(i)->setClean();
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
