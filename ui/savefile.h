// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
