/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

#ifndef LOADVALUE_H
#define LOADVALUE_H

#include <QStringList>
#include "wgv_load.h"

/* How one number of a load is shown */
struct loadValue
{
    loadValue(const wgv_load &l, const wgv_load::component &c);

    QString name, unit;
    double factor; // from the saved number to the unit
};

QStringList loadNames(); // in the order of wgv_load::form
QString loadText(const wgv_load &l); // all numbers with their units

#endif // LOADVALUE_H
