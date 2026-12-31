// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLINSETTINGS_H
#define COLINSETTINGS_H

#include "settingsmodel.h"
#include "unitsettings.h"
#include "viewportsettings.h"

/* The settings of Colin */
class colinSettings : public settingsModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ColinSettingsModel)
    QML_UNCREATABLE("")
    Q_PROPERTY(QVariantList units READ units NOTIFY changed) // maps with name, choices and current
    Q_PROPERTY(int precision READ precision WRITE setPrecision NOTIFY changed)
    Q_PROPERTY(QVariantList wheelScales READ wheelScales CONSTANT) // maps with name and elements
    Q_PROPERTY(int ctrlWheel READ ctrlWheel WRITE setCtrlWheel NOTIFY changed)
    Q_PROPERTY(int shiftWheel READ shiftWheel WRITE setShiftWheel NOTIFY changed)
public:
    colinSettings();

    QVariantList units() const;
    Q_INVOKABLE void chooseUnit(int setting, int unit);
    int precision() const { return uS.precision(); }
    void setPrecision(int p);

    QVariantList wheelScales() const;
    int ctrlWheel() const { return vS.wheelMod(Qt::ControlModifier).toInt(); }
    int shiftWheel() const { return vS.wheelMod(Qt::ShiftModifier).toInt(); }
    void setCtrlWheel(int elements);
    void setShiftWheel(int elements);

private:
    void restoreOthers() override;

    unitSettings &uS = unitSettings::instance();
    viewPortSettings &vS = viewPortSettings::instance();
};

#endif // COLINSETTINGS_H
