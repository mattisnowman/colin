/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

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
