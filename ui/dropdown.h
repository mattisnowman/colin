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

#ifndef DROPDOWN_H
#define DROPDOWN_H

#include <QAbstractButton>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QVBoxLayout>

/* A button of a drop-down panel, the same look as the load case selector.
 * The icon size has to be set before the panel is shown for the first time */
class panelButton : public QAbstractButton
{
    Q_OBJECT
public:
    panelButton(const QIcon &icon, const QString &name, QWidget *parent = 0);

    void setGrayIfOff(const bool &on) { grayIfOff = on; }
    void setMarked(const bool &on);
    QSize sizeHint() const;

protected:
    void paintEvent(QPaintEvent *);

private:
    int iconSpace() const { return iconSize().width() + 10; }

    bool grayIfOff;
    bool marked; // with the arrow keys
};

/* The panels that drop from the buttons of the toolbar. It is a menu to open and
 * close like one, but it has widgets and no actions. The arrow keys and Enter work
 * for all of its panelButtons, and a click next to them does not close it */
class dropDown : public QMenu
{
    Q_OBJECT
public:
    explicit dropDown(QWidget *parent = 0);

    QSize sizeHint() const { return box->totalSizeHint(); }
    void addButton(QAction *a);

protected:
    void paintEvent(QPaintEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void keyPressEvent(QKeyEvent *e);

    QVBoxLayout *box;

private slots:
    void mark(panelButton *b = 0);

private:
    panelButton *marked;
};

#endif // DROPDOWN_H
