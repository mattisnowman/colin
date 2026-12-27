// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SAVEDIALOG_H
#define SAVEDIALOG_H

#include <functional>

#include <QWidget>

// Saves with write(path) and asks for the path if it is empty. kind and suffix describe the files.
// false: it was canceled or the file can't be written
bool saveWithDialog(QWidget *parent, QString path, const QString &name, const QString &kind, const QString &suffix,
                    const std::function<bool(const QString &)> &write);

#endif // SAVEDIALOG_H
