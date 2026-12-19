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

#ifndef LIBWIDGET_H
#define LIBWIDGET_H

#include <QTableWidget>

#include "colin_namespace.h"

/* The materials or the cross sections of the library. It looks and works like the lists
 * of the tree: a click edits a cell, and the last row adds a new one */
class libTable : public QTableWidget
{
    Q_OBJECT
public:
    libTable(const Colin::otherAction &icon, QWidget *parent);

public slots:
    void refresh(); // shows what is in the library

protected:
    struct number
    {
        QString name;
        QString unit;
        double factor; // the number of the library, multiplied by it, has this unit
    };

    virtual QList<number> kinds() const = 0; // of the numbers
    virtual QStringList names() const = 0;
    virtual QList<double> numbers(const int &i) const = 0;
    // adds a new one if i is the count
    virtual void write(const int &i, const QString &name, const QList<double> &numbers) = 0;
    virtual void remove(const int &i) = 0;
    // the one of new beams
    virtual int current() const = 0;
    virtual void setCurrent(const int &i) = 0;

    void contextMenuEvent(QContextMenuEvent *e) override;

private slots:
    void change(const int &row, const int &column); // after the user has edited a cell
    void choose(const int &row);
    void removeSelected();

private:
    Colin::otherAction icon;
};

/* The page with the library */
class libWidget : public QWidget
{
    Q_OBJECT
public:
    explicit libWidget(QWidget *parent = 0);
};

#endif // LIBWIDGET_H
