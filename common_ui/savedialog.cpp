/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#include "savedialog.h"

#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>

#ifdef Q_OS_WASM
// A web page can't write to the disk. It saves to files of its own, which are
// gone when the page is closed, and the browser downloads a copy.

static QString askPath(QWidget *parent, const QString &name, const QString &, const QString &suffix)
{
    const QString chosen = QInputDialog::getText(
        parent, QObject::tr("save file"), QObject::tr("file name"), QLineEdit::Normal, name);
    if(chosen.isEmpty())
        return QString();
    return QDir::home().filePath(chosen.endsWith(suffix) ? chosen : chosen + suffix);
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
static QString askPath(QWidget *parent, const QString &, const QString &kind, const QString &suffix)
{
    const QString path = QFileDialog::getSaveFileName(
        parent, QObject::tr("save file"), QDir::homePath(), kind + " (*" + suffix + ")");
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
