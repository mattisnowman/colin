// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SHORTCUTS_H
#define SHORTCUTS_H

#include <QKeySequence>
#include <QObject>
#include <QPixmap>
#include <QtQmlIntegration/qqmlintegration.h>

/* The keys of the actions, for QML. The ones that the user has chosen are saved with the name of the action */
class shortcuts : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Shortcuts)
    QML_SINGLETON
public:
    Q_INVOKABLE static QKeySequence standard(const QVariant &keys); // a standard key or a text
    Q_INVOKABLE static QKeySequence chosen(const QString &action, const QVariant &standardKeys);
    Q_INVOKABLE static void choose(const QString &action, const QKeySequence &keys);

    Q_INVOKABLE static QString text(const QKeySequence &keys) { return keys.toString(QKeySequence::NativeText); }
    Q_INVOKABLE static QPixmap picture(const QKeySequence &keys);

    // of the pressed keys, only the modifiers while the rest is still missing
    Q_INVOKABLE static QKeySequence pressed(int key, int modifiers, const QString &text);
    Q_INVOKABLE static bool isModifier(int key);
};

#endif // SHORTCUTS_H
