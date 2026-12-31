// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

// The settings of Colin
SettingsPage {
    id: page

    required property ColinProgram program
    settings: program.settings

    component WheelRow: SettingRow {
        id: row
        property string key
        choices: page.program.settings.wheelScales.map(s => s.name)
        values: page.program.settings.wheelScales.map(s => s.elements)
        Row {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6
            Picture { height: 24; width: implicitWidth * height / Math.max(1, implicitHeight); pixmap: Icons.key(row.key) }
            Label { anchors.verticalCenter: parent.verticalCenter; text: "+" }
            Icon { name: "mouse_wheel" }
        }
    }

    units: [
        Repeater {
            model: page.program.settings.units.length // they stay when a value changes
            SettingRow {
                required property int index
                readonly property var unit: page.program.settings.units[index]
                name: unit.name
                choices: unit.choices
                value: unit.current
                onChosen: v => page.program.settings.chooseUnit(index, v)
            }
        },
        SettingRow { name: qsTr("precision"); choices: [2, 3, 4, 5, 6, 7, 8]; values: choices; value: page.program.settings.precision; onChosen: v => page.program.settings.precision = v }
    ]
    others: [
        PageTitle { text: qsTr("Mouse wheel") },
        WheelRow { key: qsTr("Ctrl"); value: page.program.settings.ctrlWheel; onChosen: v => page.program.settings.ctrlWheel = v },
        WheelRow { key: qsTr("Shift"); value: page.program.settings.shiftWheel; onChosen: v => page.program.settings.shiftWheel = v }
    ]
}
