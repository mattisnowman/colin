// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SAVEFILE_H
#define SAVEFILE_H

#include <QWidget>

#include "document.h"

// Asks for a name if the path is empty. false: it was canceled or the file can't be written
bool saveFile(document *file, const QString &path, QWidget *parent);

#endif // SAVEFILE_H
