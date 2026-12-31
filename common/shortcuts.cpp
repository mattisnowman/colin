// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "shortcuts.h"

#include <QSettings>

#include "svgicons.h"

QKeySequence shortcuts::standard(const QVariant &keys)
{
    return keys.typeId() == QMetaType::QString ? QKeySequence(keys.toString()) : QKeySequence(QKeySequence::StandardKey(keys.toInt()));
}

QKeySequence shortcuts::chosen(const QString &action, const QVariant &standardKeys)
{
    const QVariant saved = QSettings().value("keys/" + action);
    return saved.isValid() ? QKeySequence(saved.toString()) : standard(standardKeys);
}

void shortcuts::choose(const QString &action, const QKeySequence &keys)
{
    QSettings().setValue("keys/" + action, keys.toString(QKeySequence::PortableText));
}

QPixmap shortcuts::picture(const QKeySequence &keys)
{
    return svgIcons::keys(keys);
}

bool shortcuts::isModifier(int key)
{
    static const QList<int> modifiers = {Qt::Key_Control, Qt::Key_Shift, Qt::Key_Alt, Qt::Key_AltGr, Qt::Key_Meta, Qt::Key_unknown};
    return modifiers.contains(key);
}

QKeySequence shortcuts::pressed(int key, int modifiers, const QString &text)
{
    modifiers &= ~int(Qt::KeypadModifier);
    if(isModifier(key))
        return QKeySequence(modifiers);
    // some keyboards need Shift to write a symbol like +, it is no part of the shortcut then
    if(!text.isEmpty() && (text.at(0).isPunct() || text.at(0).isSymbol()))
        modifiers &= ~int(Qt::ShiftModifier);
    return QKeySequence(modifiers | key);
}
