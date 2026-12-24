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

#ifndef TABBAR_H
#define TABBAR_H

#include <QIcon>
#include <QToolBar>

/* The open files at the bottom of the window, with the name of the program on the right */
class tabBar : public QToolBar
{
    Q_OBJECT
public:
    struct tab
    {
        QString name;
        QIcon icon;
    };

    tabBar(const QString &program, const QIcon &programIcon, QWidget *parent);
    void setTabs(const QList<tab> &tabs, int current);

signals:
    void selected(int i);
    void closed(int i);
    void added();

protected:
    void paintEvent(QPaintEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override { update(); }
    void leaveEvent(QEvent *) override { update(); }
    void mousePressEvent(QMouseEvent *e) override;

private:
    QRect closeRect(int i) const;
    QRect plusRect() const;
    int tabLength() const;
    int distance() const; // from one tab to the next, they overlap

    const QString program;
    const QIcon programIcon;
    QList<tab> tabs;
    int current = 0;
};

#endif // TABBAR_H
