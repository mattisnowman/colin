// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATOR_H
#define CALCULATOR_H

#include <QTimer>

#include "structure.h"

/* Calculates the structure of a file, on demand or after every change, and fits the scales */
class calculator : public QObject
{
    Q_OBJECT
public:
    explicit calculator(Structure *tw);

    bool isAutomatic = true; // after every change

    void calculate();
    void calculateIfNeeded(); // only if it is automatic
    void recalculate(bool withMessage);
    void stopWaiting() { pause.stop(); }

signals:
    void finished(const QString &message, const QString &icon);

private:
    void sendMessage();

    Structure *tw;
    QTimer pause; // slow structures wait for one
};

#endif // CALCULATOR_H
