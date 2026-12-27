// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "loadvalue.h"
#include "unitsettings.h"

#include <QCoreApplication>

loadValue::loadValue(const Load &l, const Load::component &c)
{
    if(l.isTemperature())
    {
        name = c == Load::X ? "T" : "dT/dz";
        unit = c == Load::X ? "K" : "K/m";
        factor = 1;
    }
    else if(l.isDisplacement())
    {
        name = c == Load::X ? "ux" : c == Load::Z ? "uz"
                                                  : QString(QChar(0x03C6));
        unit = c == Load::Phi ? QString(QChar(0x00B0)) : "mm";
        factor = c == Load::Phi ? ANGLEPREFIX : 1000;
    }
    else if(c == Load::Phi)
    {
        name = "M";
        unit = unitSettings::instance().unitM();
        factor = MPREFIX;
    }
    else
    {
        name = c == Load::X ? "Px" : "Pz";
        unit = unitSettings::instance().unitP() + (l.isDistributed() ? "/m" : "");
        factor = PPREFIX;
    }
}

static QString tr(const char *text)
{
    return QCoreApplication::translate("load", text);
}

const QStringList &loadNames()
{
    static const QStringList names = {tr("load on node"),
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
    return names;
}

QString loadText(const Load &l)
{
    QStringList values;
    for(const Load::component c : {Load::X, Load::Z, Load::Phi})
    {
        const loadValue v(l, c);
        if(l.has(c))
            values << unitSettings::instance().text(l.value(c) * v.factor) + " " + v.unit;
    }
    return values.join(", ");
}
