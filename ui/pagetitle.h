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

#ifndef PAGETITLE_H
#define PAGETITLE_H

#include <QLabel>

/* The big [titles] on the pages without a file */
class pageTitle : public QLabel
{
public:
    pageTitle(const QString &text, QWidget *parent) :
        QLabel("[" + text + "]", parent)
    {
        QFont f = font();
        f.setPointSize(40);
        setFont(f);
    }
};

#endif // PAGETITLE_H
