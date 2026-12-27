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
    loadSetMenu(Structure *tw, int load, QWidget *parent);

    static QIcon icon(const QColor &color);
    static QIcon setsIcon(bool combination, bool add = false);

private slots:
    void setChosen(QAction *a);

private:
    Structure *tw;
    const int load;
};

#endif // LOADSETMENU_H
