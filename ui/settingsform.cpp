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

#include "settingsform.h"

#include <QComboBox>
#include <QEvent>
#include <QLabel>

settingsForm::settingsForm(QWidget *parent) :
    QWidget(parent)
{
    form = new QFormLayout(this);
    form->setContentsMargins(0, 0, 0, 0);
}

QWidget *settingsForm::addList(const QString &name, const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set)
{
    return addList(new QLabel(name, this), entries, current, set);
}

QWidget *settingsForm::addList(QWidget *name, const QList<QPair<QString, int>> &entries, const int &current, const std::function<void(int)> &set)
{
    QComboBox *box = new QComboBox(this);
    for(const QPair<QString, int> &e : entries)
        box->addItem(e.first, e.second);
    box->setCurrentIndex(box->findData(current));
    box->installEventFilter(this);
    connect(box, &QComboBox::currentIndexChanged, this, [=](int i)
            { set(box->itemData(i).toInt()); });
    form->addRow(name, box);
    return box;
}

// the wheel above a list scrolls the page, it must not change a setting on the way
bool settingsForm::eventFilter(QObject *o, QEvent *e)
{
    if(e->type() != QEvent::Wheel)
        return QWidget::eventFilter(o, e);
    e->ignore(); // the parent gets it
    return true;
}
