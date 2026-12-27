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
static QString askPath(QWidget *parent, const QString &name, const QString &kind, const QString &suffix)
{
    const QString path = QFileDialog::getSaveFileName(
        parent, QObject::tr("save file"), QDir::home().filePath(withSuffix(name, suffix)), kind + " (*" + suffix + ")");
    if(path.isEmpty() || path.endsWith(suffix) || QFileInfo::exists(path + suffix))
        return path;
    return path + suffix;
}
#endif

bool saveWithDialog(QWidget *parent, QString path, const QString &name, const QString &kind, const QString &suffix,
                    const std::function<bool(const QString &)> &write)
{
#ifdef Q_OS_WASM
    path.clear(); // every download gets a name
#endif
    if(path.isEmpty())
        path = askPath(parent, name, kind, suffix);
    if(path.isEmpty())
        return false;
    bool ok = write(path);
#ifdef Q_OS_WASM
    ok = ok && download(path);
#endif
    if(!ok)
        QMessageBox::warning(parent, QObject::tr("save file"), QObject::tr("The file can't be written."));
    return ok;
}
