// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import Common
import Colin

// The active combinations. Under the mouse all of them are listed, a click shows or hides the results
HoverBox {
    id: box

    required property var combinations // of a file
    signal toggled(int number)
    readonly property var shown: {
        if (isOpen)
            return combinations
        const active = combinations.filter(c => c.isActive)
        if (!active.length)
            return [{name: qsTr("no combination"), isActive: true, number: -1}]
        if (active.length > 3)
            return [active[0], active[1], {name: qsTr("and %1 more").arg(active.length - 2), isActive: true, number: -1}]
        return active
    }

    ColumnLayout {
        spacing: box.gap
        Repeater {
            model: box.shown
            PictureButton {
                required property var modelData
                text: modelData.name
                Layout.fillWidth: true
                picture: ViewSettings.combinationIcon
                checked: modelData.isActive
                isGray: !checked
                onClicked: if (modelData.number >= 0) box.toggled(modelData.number)
            }
        }
    }
}
