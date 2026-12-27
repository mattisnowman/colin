// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "savedialog.h"

#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>

static QString withSuffix(const QString &name, const QString &suffix)
{
    return name.endsWith(suffix) ? name : name + suffix;
}

#ifdef Q_OS_WASM
// A web page can't write to the disk. It saves to files of its own, which are
// gone when the page is closed, and the browser downloads a copy.

const bool alwaysAsks = true; // every download gets a name

static QString askPath(QWidget *parent, const QString &name, const QString &, const QString &suffix)
{
    const QString chosen = QInputDialog::getText(
        parent, QObject::tr("save file"), QObject::tr("file name"), QLineEdit::Normal, name);
    if(chosen.isEmpty())
        return QString();
    return QDir::home().filePath(withSuffix(chosen, suffix));
}

static bool download(const QString &path)
{
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly))
        return false;
    QFileDialog::saveFileContent(file.readAll(), QFileInfo(path).fileName());
    return true;
}
#else
const bool alwaysAsks = false;

static QString askPath(QWidget *parent, const QString &name, const QString &kind, const QString &suffix)
{
    const QString path = QFileDialog::getSaveFileName(
        parent, QObject::tr("save file"), QDir::home().filePath(withSuffix(name, suffix)), kind + " (*" + suffix + ")");
    if(path.isEmpty() || path.endsWith(suffix) || QFileInfo::exists(path + suffix))
        return path;
    return path + suffix;
}

// the file is on the disk already
static bool download(const QString &)
{
    return true;
}
#endif

QString pathToSave(QWidget *parent, const QString &path, const QString &name, const QString &kind, const QString &suffix)
{
    return path.isEmpty() || alwaysAsks ? askPath(parent, name, kind, suffix) : path;
}

bool finishSaving(QWidget *parent, const QString &path, bool written)
{
    if(written && download(path))
        return true;
    QMessageBox::warning(parent, QObject::tr("save file"), QObject::tr("The file can't be written."));
    return false;
}
