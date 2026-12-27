// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "closedialog.h"
#include <QGridLayout>
#include <QScrollArea>
#include <QVBoxLayout>
#include "colinicons.h"

closeDialog::closeDialog(const QList<document *> &files, const QList<document *> &selected, QWidget *parent) :
    QDialog(parent), files(files)
{
    QGridLayout *layout = new QGridLayout(this);
    QPushButton *ok = new QPushButton(colinIcons::instance().icon(Colin::Ok), tr("save selected"), this);
    QPushButton *wS = new QPushButton(QIcon(colinIcons::instance().icon(Colin::Close).pixmap(32, QIcon::Normal, QIcon::On)), tr("exit without saving"), this);
    QPushButton *escape = new QPushButton(colinIcons::instance().icon(Colin::Close), tr("don't exit"), this);
    QScrollArea *scrollArea = new QScrollArea(this);
    layout->addWidget(scrollArea, 0, 0, 1, 3);
    layout->addWidget(ok, 1, 0, 1, 1);
    layout->addWidget(wS, 1, 1, 1, 1);
    layout->addWidget(escape, 1, 2, 1, 1);

    QWidget *area = new QWidget(this);
    QVBoxLayout *list = new QVBoxLayout(area);

    for(document *file : files)
    {
        const bool changed = file->isChanged();
        QCheckBox *check = new QCheckBox(changed ? file->name() : file->name() + " - " + tr("unchanged"));
        check->setEnabled(changed);
        check->setChecked(changed && selected.contains(file));
        checker.append(check);
        list->addWidget(check);
    }
    scrollArea->setWidget(area); // at last, the dialog gets the size of it
    setWindowIcon(colinIcons::instance().icon(Colin::Save));
    setWindowTitle(tr("save changed files?"));

    connect(ok, &QPushButton::clicked, this, &closeDialog::accept);
    connect(escape, &QPushButton::clicked, this, &closeDialog::reject);
    connect(wS, &QPushButton::clicked, this, [this]
            {
                for(QCheckBox *check : checker)
                    check->setChecked(false);
                accept(); });
}

QList<document *> closeDialog::selected() const
{
    QList<document *> all;
    for(int i = 0; i < files.size(); i++)
        if(checker[i]->isChecked())
            all.append(files[i]);
    return all;
}
