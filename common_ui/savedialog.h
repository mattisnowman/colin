// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SAVEDIALOG_H
#define SAVEDIALOG_H

#include <QWidget>

// Where to save, asks if the path is empty. kind and suffix describe the files. Empty: it was canceled
QString pathToSave(QWidget *parent, const QString &path, const QString &name, const QString &kind, const QString &suffix);
// After writing the file: shows a message if it failed, the browser downloads the file. Returns if it is saved
bool finishSaving(QWidget *parent, const QString &path, bool written);

#endif // SAVEDIALOG_H
