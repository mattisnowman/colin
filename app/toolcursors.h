// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TOOLCURSORS_H
#define TOOLCURSORS_H

#include <QCursor>

#include "colin_namespace.h"

QCursor toolCursor(Colin::Action tool);
QCursor dragCursor(const QString &icon); // the name of what is dragged, it can be empty

#endif // TOOLCURSORS_H
