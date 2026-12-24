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

#ifndef SETTINGSFORM_H
#define SETTINGSFORM_H

#include <functional>

#include <QFormLayout>
#include <QList>
#include <QPair>
#include <QWidget>

/* Settings below each other. The lists to choose from have their names in front */
class settingsForm : public QWidget
{
public:
    explicit settingsForm(QWidget *parent);
    void addTitle(const QString &text);
    void addText(const QString &text);
    void addWide(QWidget *w); // without a name
    // set gets the number of the chosen entry
    QWidget *addList(QWidget *name, const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set);
    QWidget *addList(const QString &name, const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set);

private:
    QFormLayout *form;
};

#endif // SETTINGSFORM_H
