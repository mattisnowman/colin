// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SWIDGET_H
#define SWIDGET_H

#include "settingspage.h"

/* The page with the settings */
class sWidget : public settingsPage
{
public:
    explicit sWidget(QWidget *parent = 0);

private:
    void fill(settingsForm *form) override;
    void restoreOthers() override;
};

#endif // SWIDGET_H
