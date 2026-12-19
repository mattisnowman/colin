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

#ifndef FORMMENU_H
#define FORMMENU_H

#include <functional>

#include <QGridLayout>
#include <QIcon>
#include <QLineEdit>
#include <QList>
#include <QMenu>
#include <QPair>

/* Fields, switches and lists with their names. Everything is read with a function and
 * changed with another one. A number is changed with Enter, or when its field loses the focus */
class menuForm : public QWidget
{
    Q_OBJECT
public:
    typedef std::function<double()> getNumber;
    typedef std::function<void(double)> setNumber;
    typedef std::function<int()> getInt;
    typedef std::function<void(int)> setInt;

    enum class Mode
    {
        PickOne, // the value is the id of the button that is on
        Switches // the value is the sum of the ids of all buttons that are on
    };
    using enum Mode;

    explicit menuForm(QWidget *parent = 0);

    void addTitle(const QIcon &icon, const QString &title);

    // get returns NaN if there is no value, the field shows the text of hint then.
    // optional: the field can be cleared, set gets NaN. It is disabled without a value otherwise
    void addNumber(const QString &name, const QString &unit, const getNumber &get, const setNumber &set,
                   const std::function<QString()> &hint = std::function<QString()>(), const bool &optional = false);
    void addButtons(const QString &name, const Mode &mode, const QList<QPair<int, QIcon>> &buttons,
                    const getInt &get, const setInt &set);
    void addList(const QString &name, const QStringList &items, const getInt &get, const setInt &set);

    void focusFirst();

public slots:
    void refresh(); // forgets the numbers that are typed but not applied
    void apply();

signals:
    void changed();

protected:
    void keyPressEvent(QKeyEvent *e);
    void mousePressEvent(QMouseEvent *) {} // QMenu closes after a click between the fields
    void mouseReleaseEvent(QMouseEvent *) {}
    bool focusNextPrevChild(bool next);

private:
    struct number
    {
        QLineEdit *edit;
        getNumber get;
        setNumber set;
        std::function<QString()> hint;
        bool optional;
        QString text() const; // the rounded value
    };

    void apply(const number &n);

    QGridLayout *grid;
    QList<number> numbers;
    QList<std::function<void()>> refreshers; // of the buttons and lists
};

/* A normal menu with a form as its first entry */
class formMenu : public QMenu
{
    Q_OBJECT
public:
    explicit formMenu(QWidget *parent = 0);
    formMenu(const QString &title, QWidget *parent = 0);

    menuForm *form() const { return form_; }
    void open(const QPoint &pos); // the menu deletes itself afterwards

protected:
    void keyPressEvent(QKeyEvent *e);

private:
    void init();

    menuForm *form_;
};

#endif // FORMMENU_H
