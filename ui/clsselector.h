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

#ifndef CLSSELECTOR_H
#define CLSSELECTOR_H

#include <QWidget>
#include "wgv_tw.h"

/* the box with the active combinations in the top left corner of the viewport,
 * all of them are listed under the mouse: a click shows or hides the results.
 * hidden as long as the current file has no combinations */
class clsSelector : public QWidget
{
    Q_OBJECT
public:
    explicit clsSelector(QWidget *parent = 0);

    void allowToShow(bool allow); // only one viewport has this box
    QSize sizeHint() const;

signals:
    void resized();

public slots:
    void setTw(wgv_tw *t);
    void dumpTw(QObject *o);
    void actualize();

protected:
    void paintEvent(QPaintEvent *);
    void mouseMoveEvent(QMouseEvent *);
    void mousePressEvent(QMouseEvent *e);
    void mouseReleaseEvent(QMouseEvent *e);
    void enterEvent(QEnterEvent *);
    void leaveEvent(QEvent *);

private:
    class row
    {
    public:
        row(const QString &t, const int &c) :
            text(t), cls(c) {}
        QString text;
        int cls; // -1: just a text
    };
    QList<row> rows() const;
    QRect rowRect(const int &i) const;

    wgv_tw *tw;
    bool allowed;
    bool mouseOver;
    bool mousePressed;
};

#endif // CLSSELECTOR_H
