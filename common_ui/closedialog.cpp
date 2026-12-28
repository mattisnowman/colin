// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "closedialog.h"

#include <QGridLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "svgicons.h"

closeDialog::closeDialog(const QList<file> &files, QWidget *parent) :
    QDialog(parent)
{
    QGridLayout *layout = new QGridLayout(this);
    QPushButton *ok = new QPushButton(svgIcons::svgIcon("ok"), tr("save selected"), this);
    QPushButton *wS = new QPushButton(QIcon(svgIcons::svgIcon("close").pixmap(32, QIcon::Normal, QIcon::On)), tr("quit without saving"), this);
    QPushButton *escape = new QPushButton(svgIcons::svgIcon("close"), tr("don't quit"), this);
    QScrollArea *scrollArea = new QScrollArea(this);
    layout->addWidget(scrollArea, 0, 0, 1, 3);
    layout->addWidget(ok, 1, 0, 1, 1);
    layout->addWidget(wS, 1, 1, 1, 1);
    layout->addWidget(escape, 1, 2, 1, 1);

    QWidget *area = new QWidget(this);
    QVBoxLayout *list = new QVBoxLayout(area);

    for(const file &f : files)
    {
        QCheckBox *check = new QCheckBox(f.isChanged ? f.name : f.name + " - " + tr("unchanged"));
        check->setEnabled(f.isChanged);
        check->setChecked(f.isChanged && f.save);
        checker.append(check);
        list->addWidget(check);
    }
    scrollArea->setWidget(area); // at last, the dialog gets the size of it
    setWindowIcon(svgIcons::svgIcon("save"));
    setWindowTitle(tr("save changed files?"));

    connect(ok, &QPushButton::clicked, this, &closeDialog::accept);
    connect(escape, &QPushButton::clicked, this, &closeDialog::reject);
    connect(wS, &QPushButton::clicked, this, [this]
            {
                for(QCheckBox *check : checker)
                    check->setChecked(false);
                accept(); });
}

QMessageBox::StandardButton askToSave(QWidget *parent, const QString &name)
{
    QMessageBox question(parent);
    question.setText(QObject::tr("The file \"%1\" has been modified.").arg(name));
    question.setInformativeText(QObject::tr("Do you want to save your changes?"));
    question.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    question.setDefaultButton(QMessageBox::Save);
    return QMessageBox::StandardButton(question.exec());
}
