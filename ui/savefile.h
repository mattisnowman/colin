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

#ifndef SAVEFILE_H
#define SAVEFILE_H

#include <QWidget>

// Saving, opening and closing of files, i is an open one. Saving asks for a name if there is none.
// false: it was canceled or the file can't be written
bool saveFile(const int &i, QWidget *parent);
bool saveFileAs(const int &i, QWidget *parent);

// with a message if it is not possible
void openFile(const QString &path, QWidget *parent);

// asks if a changed file should be saved
void closeFile(const int &i, QWidget *parent);

#endif // SAVEFILE_H
