// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common

// A menu with values, they are in a Form. They change with every input, the menu stays open
Menu {
    id: menu

    property string picture // in the menu above
    icon { source: Icons.path + picture; color: "transparent"; width: 16; height: 16 }
    readonly property var entries: Array.from({length: count}, (_, i) => itemAt(i))

    width: Math.max(0, ...entries.map(e => e.implicitWidth)) + 2 * padding
    delegate: MenuItem {} // with the icon of the menu
    onOpened: entries.find(e => e instanceof Form)?.start()
    onAboutToHide: contentItem.forceActiveFocus() // writes the open field

    component Title: Row { // the first line
        property alias picture: icon.name
        property alias text: label.text

        padding: 6
        spacing: 6
        Icon { id: icon; width: 16; anchors.verticalCenter: parent.verticalCenter }
        Label { id: label; font.bold: true }
    }
}
