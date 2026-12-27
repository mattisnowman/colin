// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef LOADVALUE_H
#define LOADVALUE_H

#include <QStringList>
#include "load.h"

/* How one number of a load is shown */
struct loadValue
{
    loadValue(const Load &l, const Load::component &c);

    QString name, unit;
    double factor; // from the saved number to the unit
};

QStringList loadNames();         // in the order of Load::form
QString loadText(const Load &l); // all numbers with their units

#endif // LOADVALUE_H
