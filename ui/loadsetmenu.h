// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LOADSETMENU_H
#define LOADSETMENU_H

#include <QMenu>
#include "structure.h"

/* submenu of the load menus: chooses the basic load set of a load
 * (of all selected loads if the load is one of them) */
class loadSetMenu : public QMenu
{
    Q_OBJECT
public:
    explicit loadSetMenu(QWidget *parent = 0);

    void set(const int &load);

    static QIcon icon(const QColor &color);
    static QIcon setsIcon(bool combination, bool add = false);

private slots:
    void setChosen(QAction *a);

private:
    int cLoad;
};

#endif // LOADSETMENU_H
