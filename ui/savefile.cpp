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

#include <QMessageBox>

#include "filelist.h"
#include "savedialog.h"

static bool save(const int &i, const QString &path, QWidget *parent)
{
    return saveWithDialog(parent, path, filelist::instance().filename(i), QObject::tr("structures"), ".xcs",
                          [i](const QString &p) { return filelist::instance().saveAs(i, p); });
}

bool saveFile(const int &i, QWidget *parent)
{
    return save(i, filelist::instance().filepath(i), parent);
}

bool saveFileAs(const int &i, QWidget *parent)
{
    return save(i, QString(), parent);
}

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
