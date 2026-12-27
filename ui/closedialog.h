// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CLOSEDIALOG_H
#define CLOSEDIALOG_H

#include <QDialog>
#include <QCheckBox>
#include <QPushButton>

class closeDialog : public QDialog
{
    Q_OBJECT
public:
    explicit closeDialog(QWidget *parent = 0);

private slots:
    void oke();
    void saveAll();

private:
    QList<QCheckBox *> checker;
};

#endif // CLOSEDIALOG_H
