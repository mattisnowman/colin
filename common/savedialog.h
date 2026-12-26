/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#ifndef SAVEDIALOG_H
#define SAVEDIALOG_H

#include <functional>

#include <QWidget>

// Saves with write(path) and asks for the path if it is empty. kind and suffix describe the files.
// false: it was canceled or the file can't be written
bool saveWithDialog(QWidget *parent, QString path, const QString &name, const QString &kind, const QString &suffix,
                    const std::function<bool(const QString &)> &write);

#endif // SAVEDIALOG_H
