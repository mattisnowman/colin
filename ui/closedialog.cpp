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

#include "closedialog.h"
#include <QGridLayout>
#include <QScrollArea>
#include <QVBoxLayout>
#include "colinicons.h"
#include "filelist.h"
#include "savefile.h"

closeDialog::closeDialog(QWidget *parent) :
    QDialog(parent)
{
    QGridLayout *layout = new QGridLayout(this);
    QPushButton *ok = new QPushButton(colinIcons::instance().icon(Colin::Ok), tr("save selected"), this);
    QPushButton *sA = new QPushButton(colinIcons::instance().icon(Colin::Save), tr("save all"), this);
    QPushButton *wS = new QPushButton(QIcon(colinIcons::instance().icon(Colin::Close).pixmap(32, QIcon::Normal, QIcon::On)), tr("exit without saving"), this);
    QPushButton *escape = new QPushButton(colinIcons::instance().icon(Colin::Close), tr("don't exit"), this);
    QScrollArea *scrollArea = new QScrollArea(this);
    layout->addWidget(scrollArea, 0, 0, 1, 4);
    layout->addWidget(ok, 1, 0, 1, 1);
    layout->addWidget(sA, 1, 1, 1, 1);
    layout->addWidget(wS, 1, 2, 1, 1);
    layout->addWidget(escape, 1, 3, 1, 1);

    QWidget *area = new QWidget(this);
    QVBoxLayout *files = new QVBoxLayout(area);
    filelist &fL = filelist::instance();

    for(int i = 0; i < fL.filecount(); i++)
    {
        checker.append(new QCheckBox(fL.filename(i)));
        if(!fL.isChanged(i))
        {
            checker[i]->setDisabled(true);
            checker[i]->setText(checker[i]->text() + " - " + tr("unchanged"));
        }
        else
        {
            checker[i]->setChecked(true);
        }
        files->addWidget(checker[i]);
    }
    scrollArea->setWidget(area); // at last, the dialog gets the size of it
    setWindowIcon(colinIcons::instance().icon(Colin::Save));
    setWindowTitle(tr("save changed files?"));

    connect(ok, SIGNAL(clicked()),
                       this, SLOT(oke()));
    connect(sA, SIGNAL(clicked()),
                       this, SLOT(saveAll()));
    connect(escape, SIGNAL(clicked()),
                           this, SLOT(reject()));
    connect(wS, SIGNAL(clicked()),
                       this, SLOT(accept()));
}

void closeDialog::oke()
{
    for(int i = 0; i < checker.count(); i++)
    {
        if(checker[i]->isChecked() && !saveFile(i, this))
            return;
    }
    accept();
}

void closeDialog::saveAll()
{
    for(int i = 0; i < checker.count(); i++)
    {
        if(filelist::instance().isChanged(i) && !saveFile(i, this))
            return;
    }
    accept();
}
