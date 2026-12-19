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

#ifndef SWIDGET_H
#define SWIDGET_H

#include <QVBoxLayout>

#include "page.h"

/* The page with the settings */
class sWidget : public page
{
    Q_OBJECT
public:
    explicit sWidget(QWidget *parent = 0);

private slots:
    void restore();

private:
    void showSettings();

    QVBoxLayout *layout;
    QWidget *settings;
};

#endif // SWIDGET_H
