// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef ASKNUMBER_H
#define ASKNUMBER_H

#include <QInputDialog>
#include <optional>

#include "unit.h"

// Nothing if it was canceled or is not a number. Not getDouble(), it only takes the decimal sign of the system
inline std::optional<double> askNumber(QWidget *parent, const QString &title, const QString &label, double proposed)
{
    bool ok;
    const double number = fromText(QInputDialog::getText(parent, title, label, QLineEdit::Normal, editText(proposed)), &ok);
    return ok ? std::optional(number) : std::nullopt;
}

#endif // ASKNUMBER_H
