// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "selector.h"

#include <QMouseEvent>

selector::selector(QWidget *parent) :
    QWidget(parent)
{
    mouseOver = false;
    mousePressed = false;
    justOpened = false;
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
    const bool isTouch = e->deviceType() == QInputDevice::DeviceType::TouchScreen;
    if(isTouch) // it does not always enter before
        open();
    if(e->button() == Qt::LeftButton)
        mousePressed = !(isTouch && justOpened);
    justOpened = false;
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
    open();
}

void selector::open()
{
    // Qt 6 resends Enter while the mouse is still inside (e.g. when a
    // tooltip window appears or disappears), only react to real changes
    if(mouseOver)
        return;
    mouseOver = true;
    justOpened = true;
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
