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

#ifndef PAGE_H
#define PAGE_H

#include <QComboBox>
#include <QLabel>
#include <QScrollArea>
#include <QTableWidget>
#include <QWheelEvent>

/* The pages without a file, like the settings: all have the same margins,
 * are white like paper, and scroll if the window is too small */
class page : public QScrollArea
{
public:
    explicit page(QWidget *parent);
};

/* The titles on the pages, with space above */
class pageTitle : public QLabel
{
public:
    pageTitle(const QString &text, QWidget *parent);
    static QFont titleFont(QFont f); // from the font of the text
};

/* The wheel above it scrolls the page, it must not change the choice on the way */
class pageBox : public QComboBox
{
public:
    using QComboBox::QComboBox;

protected:
    void wheelEvent(QWheelEvent *e) override { e->ignore(); }
};

/* A list on a page, looks like the tree */
class pageList : public QTableWidget
{
    Q_OBJECT
public:
    enum
    {
        iconColumn,
        nameColumn,
        firstValue // the other columns are behind the name
    };

    explicit pageList(QWidget *parent);
    void setValues(const QStringList &titles);           // of the columns behind the name
    void addRow(const QIcon &icon, const QString &name); // the user can not edit it
    void showAllRows();                                  // the page scrolls instead of the list
};

#endif // PAGE_H
