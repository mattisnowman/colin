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

#include "loadvalue.h"
#include "unitsettings.h"

#include <QCoreApplication>

loadValue::loadValue(const wgv_load &l, const wgv_load::component &c)
{
    if(l.isTemperature())
    {
        name = c == wgv_load::X ? "T" : "dT/dz";
        unit = c == wgv_load::X ? "K" : "K/m";
        factor = 1;
    }
    else if(l.isDisplacement())
    {
        name = c == wgv_load::X ? "ux" : c == wgv_load::Z ? "uz" : QString(QChar(0x03C6));
        unit = c == wgv_load::Phi ? QString(QChar(0x00B0)) : "mm";
        factor = c == wgv_load::Phi ? ANGLEPREFIX : 1000;
    }
    else if(c == wgv_load::Phi)
    {
        name = "M";
        unit = unitSettings::instance().Meh();
        factor = MPREFIX;
    }
    else
    {
        name = c == wgv_load::X ? "Px" : "Pz";
        unit = unitSettings::instance().Peh() + (l.isDistributed() ? "/m" : "");
        factor = PPREFIX;
    }
}

static QString tr(const char *text)
{
    return QCoreApplication::translate("load", text);
}

QStringList loadNames()
{
    return {tr("load on node"),
            tr("moment"),
            tr("uniform load"),
            tr("increasing, linear load"),
            tr("decreasing, linear load"),
            tr("temperature change"),
            tr("temperature difference"),
            tr("double force, left"),
            tr("double force, right"),
            tr("double moment, left"),
            tr("double moment, right"),
            tr("forced displacement"),
            tr("forced rotation")};
}

QString loadText(const wgv_load &l)
{
    QStringList values;
    for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
    {
        const loadValue v(l, c);
        if(l.has(c))
            values << unitSettings::instance().text(l.value(c) * v.factor) + " " + v.unit;
    }
    return values.join(", ");
}
