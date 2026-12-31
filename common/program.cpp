// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "program.h"

#include <QApplication>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#ifdef Q_OS_WASM
#include <QFileDialog>
#endif

#include "papersettings.h"

bool programFile::open(const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly) || !read(&file))
        return false;
    setPath(path);
    return true;
}

bool programFile::save(const QString &path)
{
    QSaveFile file(path);              // the old file stays if this fails
    file.setDirectWriteFallback(true); // for folders where no new file is allowed
    if(!file.open(QIODevice::WriteOnly))
        return false;
    write(&file);
    if(!file.commit())
        return false;
    undoStack_.setClean();
    setPath(path);
    return true;
}

void programFile::setPath(const QString &path)
{
    path_ = path;
    name_ = QFileInfo(path).fileName();
    emit changed();
}

void programFile::setWarnings(const QStringList &now)
{
    if(now == warnings_)
        return;
    warnings_ = now;
    emit warningsChanged();
}

program::program(const QString &name, const QString &kind, const QString &suffix, const QString &icon, const QString &fileIcon, int snaps) :
    name_(name), kind_(kind), suffix_(suffix), icon_(icon), fileIcon_(fileIcon)
{
    const QSettings settings;
    this->snaps = settings.value("snap/to", snaps).toInt();
    snapRange = settings.value("snap/range", 15).toInt();
    recentFiles_ = settings.value("recentFileList").toStringList();
    recentFiles_.removeIf([](const QString &s)
                          { return !QFileInfo::exists(s); });
}

QVariant program::data(const QModelIndex &index, int role) const
{
    const int i = index.row();
    programFile *f = files.value(i);
    switch(role)
    {
    case Title:
        return f ? f->name() + (f->isChanged() ? "*" : "") : pages.at(i - files.size()).title;
    case File:
        return QVariant::fromValue(f);
    case Page:
        return f ? QString() : pages.at(i - files.size()).id;
    default:
        return {};
    }
}

void program::show(int tab)
{
    current_ = tab;
    if(showsFile())
        file_ = files[tab];
    emit currentChanged();
    showsOther();
}

void program::showPage(const QString &id, const QString &title)
{
    const auto isIt = [&](const page &p)
    { return p.id == id; };
    if(std::none_of(pages.begin(), pages.end(), isIt))
    {
        beginInsertRows({}, rowCount(), rowCount());
        pages.append({id, title});
        endInsertRows();
    }
    show(files.size() + std::find_if(pages.begin(), pages.end(), isIt) - pages.begin());
}

void program::newFile()
{
    addFile(createFile(tr("untitled") + QString("_%1").arg(newFileCount++) + suffix_));
}

void program::addFile(programFile *f)
{
    f->setParent(this);
    beginInsertRows({}, files.size(), files.size());
    files.append(f);
    endInsertRows();
    connect(f->undoStack(), &QUndoStack::indexChanged, f, &programFile::changed);
    connect(f->undoStack(), &QUndoStack::cleanChanged, f, &programFile::changed);
    connect(f, &programFile::changed, this, &program::updateTabs);
    show(files.size() - 1);
}

void program::openPath(const QString &file)
{
    const QString path = QFileInfo(file).absoluteFilePath();
    for(int i = 0; i < files.size(); i++)
        if(files[i]->path() == path)
            return show(i);
    programFile *f = createFile(QString());
    if(!f->open(path))
    {
        delete f;
        emit failed(tr("The file \"%1\" can't be opened.").arg(path));
        return;
    }
    const bool replace = files.size() == 1 && files.first()->isNew(); // the file of the program start
    addFile(f);
    if(replace)
        removeTab(0);
    opened();
    addRecentFile(path);
}

#ifdef Q_OS_WASM
// A web page can't write to the disk. It saves to files of its own, which are
// gone when the page is closed, and the browser downloads a copy.

static bool download(const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
        return false;
    QFileDialog::saveFileContent(file.readAll(), QFileInfo(path).fileName());
    return true;
}
#else
static bool download(const QString &) // the file is on the disk already
{
    return true;
}
#endif

bool program::save(programFile *f, const QUrl &url)
{
    const QString path = url.isEmpty() ? f->path() : url.toLocalFile();
    const bool ok = f->save(path) && download(path);
    if(ok)
        addRecentFile(f->path());
    else
        emit failed(tr("The file \"%1\" can't be written.").arg(path));
    return ok;
}

void program::removeTab(int tab)
{
    if(files.size() == 1 && tab == 0)
        newFile();
    programFile *closed = files.value(tab);
    beginRemoveRows({}, tab, tab);
    if(closed)
        files.removeAt(tab);
    else
        pages.removeAt(tab - files.size());
    endRemoveRows();

    // the current tab stays. The file before follows if it is closed itself
    const int before = qBound(0, tab - 1, int(files.size()) - 1);
    const bool showedClosed = tab == current_;
    if(closed == file_)
        file_ = files[before]; // also behind another page
    show(showedClosed ? before : current_ - (tab < current_));
    if(closed)
        closed->deleteLater();
}

QList<QObject *> program::changedFiles() const
{
    QList<QObject *> changed;
    for(programFile *f : files)
        if(f->isChanged())
            changed.append(f);
    return changed;
}

void program::addRecentFile(const QString &path)
{
    recentFiles_.removeAll(path);
    recentFiles_.prepend(path);
    recentFiles_ = recentFiles_.first(qMin(20, recentFiles_.size()));
    emit recentFilesChanged();
}

void program::aboutQt()
{
    QApplication::aboutQt();
}

void program::saveSettings() const
{
    paperSettings::instance().saveSettings();
    QSettings settings;
    settings.setValue("recentFileList", recentFiles_);
    settings.setValue("snap/to", snaps);
    settings.setValue("snap/range", snapRange);
}
