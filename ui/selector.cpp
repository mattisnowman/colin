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

#include "selector.h"

#include <QMouseEvent>

selector::selector(QWidget *parent) :
    QWidget(parent)
{
    mouseOver = false;
    mousePressed = false;
    setMouseTracking(true);
}

void selector::actualize()
{
    setFixedSize(sizeHint());
    update();
}

void selector::mouseMoveEvent(QMouseEvent *)
{
    update();
}

void selector::mousePressEvent(QMouseEvent *e)
{
    if(e->button() == Qt::LeftButton)
        mousePressed = true;
    update();
}

void selector::mouseReleaseEvent(QMouseEvent *e)
{
    if(e->button() != Qt::LeftButton || !mousePressed)
        return;
    mousePressed = false;
    update();
    clicked(e->pos());
}

void selector::enterEvent(QEnterEvent *)
{
    // Qt 6 resends Enter while the mouse is still inside (e.g. when a
    // tooltip window appears or disappears), only react to real changes
    if(mouseOver)
        return;
    mouseOver = true;
    actualize();
}

void selector::leaveEvent(QEvent *)
{
    if(!mouseOver)
        return;
    mouseOver = false;
    mousePressed = false;
    actualize();
}
