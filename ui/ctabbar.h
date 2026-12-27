// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CTABBAR_H
#define CTABBAR_H

#include "tabbar.h"

/* The open files, the settings and the library */
class cTabBar : public tabBar
{
public:
    explicit cTabBar(QWidget *parent = 0);

private:
    void actualize();
};

#endif // CTABBAR_H
