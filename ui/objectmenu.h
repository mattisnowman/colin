// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OBJECTMENU_H
#define OBJECTMENU_H

#include <QPoint>
#include <QWidget>

#include "structure.h"

/* The menus of the right mouse button in the viewport and in the tree.
 * They are created with the current values and delete themselves */
namespace objectMenu
{
    void openNode(Structure *tw, const int &node, const QPoint &pos, QWidget *parent);
    void openBeam(Structure *tw, const int &beam, const QPoint &pos, QWidget *parent);
    void openLoad(Structure *tw, const int &load, const QPoint &pos, QWidget *parent); // also temperatures
    void openEmpty(const QPoint &pos, QWidget *parent);                             // nothing below the mouse
} // namespace objectMenu

#endif // OBJECTMENU_H
