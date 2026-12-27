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

#ifndef SELECTOR_H
#define SELECTOR_H

#include <QWidget>

/* what combinationSelector and drawSelectionWidget have in common: a box that shows
 * more under the mouse and that can be clicked */
class selector : public QWidget
{
    Q_OBJECT
public:
    explicit selector(QWidget *parent);

public slots:
    virtual void actualize();

protected:
    virtual void clicked(const QPoint &pos) = 0;

    void mouseMoveEvent(QMouseEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void enterEvent(QEnterEvent *);
    void leaveEvent(QEvent *);

    bool mouseOver;
    bool mousePressed;

private:
    void open();
    bool justOpened; // a finger opens it and presses at the same time, that is no click
};

#endif // SELECTOR_H
