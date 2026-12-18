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

#ifndef DRAWSELECTIONWIDGET_H
#define DRAWSELECTIONWIDGET_H

#include <QWidget>
#include "colin_namespace.h"

/* the box with the visible results (u, N, Q, M) in the top left corner of the
 * viewport, looks like clsSelector. under the mouse it lists all of them and
 * the visible parts of the structure: a click shows or hides them */
class drawSelectionWidget : public QWidget
{
    Q_OBJECT
public:
    explicit drawSelectionWidget(int _id, QWidget *parent = 0);

    QSize sizeHint() const;

protected:
    void paintEvent(QPaintEvent *);
    void mouseMoveEvent(QMouseEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void enterEvent(QEnterEvent *);
    void leaveEvent(QEvent *);

private:
    class cell
    {
    public:
        cell(const Colin::Element &e, const QRect &r) :
            element(e), rect(r) {}
        Colin::Element element; // voidView: no result is visible
        QRect rect;
    };
    QList<cell> cells() const;
    void drawLetter(QPainter *p, const QRect &rect, const QString &letter, const Colin::Color &c, bool active);

    int id;
    bool mouseOver;
    bool mousePressed;
};

#endif // DRAWSELECTIONWIDGET_H
