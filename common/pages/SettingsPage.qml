// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Common

// The page with the settings of both programs, each one adds its own rows
ProgramPage {
    id: page

    required property SettingsModel settings
    required property ProgramActions actions
    readonly property PaperSettings paper: settings.paper
    property alias units: units.data
    function restore() {
        settings.restore()
        actions.all.forEach(a => a.setKeys(Shortcuts.standard(a.standardKeys)))
    }
    property alias others: others.data

    PageTitle { text: qsTr("Units") }
    Column { id: units; spacing: page.rowSpacing }

    PageTitle { text: qsTr("Appearance") }
    SettingRow { name: qsTr("light or dark"); choices: [qsTr("like the system"), qsTr("light"), qsTr("dark")]; value: page.settings.scheme; onChosen: v => page.settings.scheme = v }

    PageTitle { text: qsTr("Calculation page") }
    SettingRow { name: qsTr("font"); choices: [qsTr("like in a book"), qsTr("like the program")]; values: [true, false]; value: page.paper.serif; onChosen: v => page.paper.serif = v }
    SettingRow { name: qsTr("font size"); values: [80, 90, 100, 110, 125, 150, 200]; choices: values.map(v => v + " %"); value: page.paper.textSize; onChosen: v => page.paper.textSize = v }
    SettingRow { name: qsTr("spacing"); choices: [qsTr("narrow"), qsTr("normal"), qsTr("wide")]; values: [4, 8, 14]; value: page.paper.spacing; onChosen: v => page.paper.spacing = v }

    PageTitle { text: qsTr("Colors") }
    Label { text: qsTr("Click on a color to change it. The light and the dark mode have their own colors.") }
    PageList {
        width: 500
        rows: page.settings.colors
        onClicked: i => {
            colorDialog.number = i
            colorDialog.title = rows[i].name
            colorDialog.selectedColor = rows[i].color
            colorDialog.open()
        }
    }
    Column { id: others; spacing: page.rowSpacing }

    PageTitle { text: qsTr("Shortcuts") }
    Label { text: qsTr("Click on an action and press the new keys. Esc keeps the old shortcut, Backspace removes it.\nThe context menu restores it.") }
    ShortcutList { width: 500; actions: page.actions.all }
    Button { text: qsTr("restore settings"); onClicked: page.restore() }

    ColorDialog {
        id: colorDialog
        property int number
        options: ColorDialog.ShowAlphaChannel
        onAccepted: page.settings.setColor(number, selectedColor)
    }
}
