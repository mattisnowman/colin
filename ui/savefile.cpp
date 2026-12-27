// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "savefile.h"

#include <QMessageBox>

#include "filelist.h"
#include "savedialog.h"

static bool save(const int &i, const QString &path, QWidget *parent)
{
    return saveWithDialog(parent, path, filelist::instance().file(i)->name(), QObject::tr("structures"), ".xcs",
                          [i](const QString &p) { return filelist::instance().saveAs(i, p); });
}

bool saveFile(const int &i, QWidget *parent)
{
    return save(i, filelist::instance().file(i)->path(), parent);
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
    if(i >= 0 && files.file(i)->isChanged()) // the pages are < 0
    {
        QMessageBox question(parent);
        question.setText(QObject::tr("The file \"%1\" has been modified.").arg(files.file(i)->name()));
        question.setInformativeText(QObject::tr("Do you want to save your changes?"));
        question.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        question.setDefaultButton(QMessageBox::Save);
        const int answer = question.exec();
        if(answer == QMessageBox::Cancel || (answer == QMessageBox::Save && !saveFile(i, parent)))
            return;
    }
    files.removeAt(i);
}
