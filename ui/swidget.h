// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SWIDGET_H
#define SWIDGET_H

#include <QVBoxLayout>

#include "page.h"

/* The page with the settings */
class sWidget : public page
{
    Q_OBJECT
public:
    explicit sWidget(QWidget *parent = 0);

private slots:
    void restore();

private:
    void showSettings();

    QVBoxLayout *layout;
    QWidget *settings;
};

#endif // SWIDGET_H
