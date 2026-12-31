// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CSSETTINGS_H
#define CSSETTINGS_H

#include "settingsmodel.h"
#include "unit.h"

/* The settings of Colin-cs */
class csSettings : public settingsModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CsSettingsModel)
    QML_UNCREATABLE("")
    Q_PROPERTY(QStringList units READ units CONSTANT) // for all lengths
    Q_PROPERTY(int unit MEMBER unitIndex WRITE setUnit NOTIFY changed)
public:
    csSettings();
    QStringList units() const;
    void setUnit(int i);
    void saveSettings() const;

private:
    void restoreOthers() override;

    int unitIndex;
};

#endif // CSSETTINGS_H
