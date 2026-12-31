// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colinsettings.h"

#include <QSettings>

colinSettings::colinSettings() :
    settingsModel(&viewPortSettings::instance().colors())
{
    connect(this, &settingsModel::changed, &vS, &viewPortSettings::settingschanged); // draw again
}

QVariantList colinSettings::units() const
{
    QVariantList all;
    for(int i = 0; i < uS.all().size(); i++)
        all.append(QVariantMap{{"name", uS.all().at(i).name}, {"choices", uS.all().at(i).units}, {"current", uS.chosen(i)}});
    return all;
}

void colinSettings::chooseUnit(int setting, int unit)
{
    uS.choose(setting, unit);
    emit changed();
}

void colinSettings::setPrecision(int p)
{
    uS.setPrecision(p);
    emit changed();
}

QVariantList colinSettings::wheelScales() const
{
    const auto scale = [](const QString &name, const Colin::Elements &e)
    { return QVariantMap{{"name", name}, {"elements", e.toInt()}}; };
    return {scale(tr("scale deformation"), Colin::u), scale(tr("scale forces"), Colin::N),
            scale(tr("scale moments"), Colin::M), scale(tr("scale forces and moments"), Colin::N | Colin::M)};
}

void colinSettings::setCtrlWheel(int elements)
{
    vS.setCtrlMod(Colin::Elements(elements));
    emit changed();
}

void colinSettings::setShiftWheel(int elements)
{
    vS.setShiftMod(Colin::Elements(elements));
    emit changed();
}

void colinSettings::restoreOthers()
{
    QSettings saved("clazzes.org", "Colin");
    for(const char *group : {"elements", "modifier", "EH"})
        saved.remove(group);
    uS.loadSettings();
    vS.loadSettings();
}
