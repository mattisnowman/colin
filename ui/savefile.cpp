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

#include "savefile.h"

#include <QDir>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>

#include "filelist.h"

static bool written(const bool &ok, QWidget *parent)
{
    if(!ok)
        QMessageBox::warning(parent, QObject::tr("save file"), QObject::tr("The file can't be written."));
    return ok;
}

#ifdef Q_OS_WASM
// A web page can't write to the disk. It saves to files of its own, which are
// gone when the page is closed, and the browser downloads a copy.

bool saveFile(const int &i, QWidget *parent)
{
    return saveFileAs(i, parent);
}

bool saveFileAs(const int &i, QWidget *parent)
{
    filelist &files = filelist::instance();
    QString name = QInputDialog::getText(
        parent, QObject::tr("save file"), QObject::tr("file name"), QLineEdit::Normal, files.filename(i));
    if(name.isEmpty())
        return false;
    if(!name.endsWith(".xcs"))
        name += ".xcs";
    if(!written(files.saveAs(i, QDir::home().filePath(name)), parent))
        return false;
    QFile file(files.filepath(i));
    if(!written(file.open(QIODevice::ReadOnly), parent))
        return false;
    QFileDialog::saveFileContent(file.readAll(), name);
    return true;
}
#else
bool saveFile(const int &i, QWidget *parent)
{
    filelist &files = filelist::instance();
    if(files.filepath(i).isEmpty())
        return saveFileAs(i, parent);
    return written(files.save(i), parent);
}

bool saveFileAs(const int &i, QWidget *parent)
{
    QString name = QFileDialog::getSaveFileName(
        parent, QObject::tr("save file"), QDir::homePath(), QObject::tr("colin structs") + " (*.xcs)");
    if(name.isEmpty())
        return false;
    if(!name.endsWith(".xcs") && !QFileInfo::exists(name + ".xcs"))
        name += ".xcs";
    return written(filelist::instance().saveAs(i, name), parent);
}
#endif

void openFile(const QString &path, QWidget *parent)
{
    if(!filelist::instance().openT(path))
        QMessageBox::warning(parent, QObject::tr("open file"), QObject::tr("The file \"%1\" can't be opened.").arg(path));
}

void closeFile(const int &i, QWidget *parent)
{
    filelist &files = filelist::instance();
    if(i >= 0 && files.isChanged(i)) // the pages are < 0
    {
        QMessageBox question(parent);
        question.setText(QObject::tr("The file \"%1\" has been modified.").arg(files.filename(i)));
        question.setInformativeText(QObject::tr("Do you want to save your changes?"));
        question.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        question.setDefaultButton(QMessageBox::Save);
        const int answer = question.exec();
        if(answer == QMessageBox::Cancel || (answer == QMessageBox::Save && !saveFile(i, parent)))
            return;
    }
    files.removeAt(i);
}
