// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CLOSEDIALOG_H
#define CLOSEDIALOG_H

#include <QDialog>
#include <QCheckBox>
#include <QPushButton>

#include "document.h"

/* Asks which of the changed files should be saved before Colin quits */
class closeDialog : public QDialog
{
    Q_OBJECT
public:
    closeDialog(const QList<document *> &files, const QList<document *> &selected, QWidget *parent);
    QList<document *> selected() const;

private:
    const QList<document *> files;
    QList<QCheckBox *> checker;
};

#endif // CLOSEDIALOG_H
