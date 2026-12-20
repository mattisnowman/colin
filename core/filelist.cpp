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
        changeCurrentTo(files.size() - 1); // without a file this is the start page
    }
    else if(filecount() == 1)
    {
        showNew();
        delete files.takeAt(i).tw;
        g->removeStack(stacks.takeAt(i));
    }
    else
    {
        changeCurrentTo(i - 1);
        delete files.takeAt(i).tw;
        g->removeStack(stacks.takeAt(i));
    }

    emit fileClosed();
}

int filelist::filecount() const
{
    return files.size();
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
    if(current_ == StartPage)
        all.append(StartPage);
    return all;
}

void filelist::changeTab(const int &step)
{
    const QList<int> all = tabs();
    changeCurrentTo(all.at((all.indexOf(current_) + step + all.size()) % all.size()));
}

bool filelist::openT(const QString &url)
{
#ifndef QT_NO_DEBUG
    QTextStream debugS(stdout);
    debugS << "open file \"" << url << "\"" << Qt::endl;
#endif
    QFile f(url);
    if(!f.exists())
    {
#ifndef QT_NO_DEBUG
        debugS << "file does not exist! :(" << Qt::endl;
#endif
        return false;
    }
    if(!f.open(QIODevice::ReadOnly | QIODevice::Text))
    {
#ifndef QT_NO_DEBUG
        debugS << "can not open file" << Qt::endl;
#endif
        return false;
    }
    foreach(cfile file, files)
    {
        if(file.filepath == url)
        {
            this->changeCurrentTo(file.tw);
#ifndef QT_NO_DEBUG
            debugS << "file already open! switching to workspace" << Qt::endl;
#endif
            return false;
        }
    }

    wgv_tw *tw = new wgv_tw();

    XmlReader Xr(tw);

    if(Xr.read(&f))
    {
        this->append(tw, QFileInfo(url).fileName(), url);
    }
    else
    {
        delete tw;

#ifndef QT_NO_DEBUG
        debugS << Qt::endl
               << "erros while parsing/finished at:" << Xr.errors() << Qt::endl;
        if(Xr.errorString().isEmpty())
            debugS << "no errors" << Qt::endl;
#endif // QT_NO_DEBUG

        return false;
    }

    appendtoRecUsed(url);

#ifndef QT_NO_DEBUG
    debugS << Qt::endl
           << "erros while parsing/finished at:" << Xr.errors() << Qt::endl;
    if(Xr.errorString().isEmpty())
        debugS << "no errors" << Qt::endl;
#endif // QT_NO_DEBUG

    return true;
}

bool filelist::save(const int &i)
{
    QFile f(files[i].filepath);
    if(!f.open(QIODevice::ReadWrite | QIODevice::Text | QIODevice::Truncate))
        return false;

    f.flush();
    XmlWriter Xw(&f);
    Xw.writeTw(*files.at(i).tw);

    f.close();
    stacks.at(i)->setClean();
    appendtoRecUsed(files[i].filepath);
    return true;
}

bool filelist::saveAs(const int &i, const QString &url)
{
    files[i].filepath = url;
    files[i].filename = QFileInfo(url).fileName();
    emit recUsedCanged();
    return save(i);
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

QString filelist::recUsedFileName(const int &i) const
{
    if(i < recUsed.size())
        return recUsed.at(i);
    else
        return QString("");
}

void filelist::removeRecUsedFile(const int &i)
{
    if(i < recUsed.size())
        recUsed.removeAt(i);
    emit recUsedCanged();
}

void filelist::saveSettings()
{
    QSettings settings("clazzes.org", "Colin");

    settings.setValue("recentFileList", QVariant(recUsed));
}
