// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import Common
import ColinCs

// The settings of Colin-cs
SettingsPage {
    id: page

    required property CsProgram program

    settings: program.settings
    units: SettingRow { name: qsTr("lengths"); choices: page.program.settings.units; value: page.program.settings.unit; onChosen: v => page.program.settings.unit = v }
}
