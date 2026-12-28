// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "loadvalue.h"

#include <QCoreApplication>

loadValue::loadValue(const Load &l, const Load::component &c)
{
    const unitSettings &units = unitSettings::instance();
    if(l.isTemperature())
    {
        name = c == Load::X ? "T" : "dT/dz";
        unit = {c == Load::X ? "K" : "K/m"};
    }
    else if(l.isDisplacement())
    {
        name = c == Load::X ? "ux" : c == Load::Z ? "uz"
                                                  : QString(QChar(0x03C6));
        unit = c == Load::Phi ? Unit{QChar(0x00B0), ANGLEPREFIX} : units.displacement();
    }
    else if(c == Load::Phi)
    {
        name = "M";
        unit = units.moment();
    }
    else
    {
        name = c == Load::X ? "Px" : "Pz";
        unit = l.isDistributed() ? units.force().with("/m") : units.force();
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
        if(l.has(c))
            values << loadValue(l, c).unit.text(l.value(c));
    return values.join(", ");
}
