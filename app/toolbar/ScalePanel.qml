// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Common
import Colin

// The scales of the drawing with a slider for each one
DropDown {
    id: scales

    required property ColinActions actions

    padding: 12
    Repeater {
        model: scales.visible ? 5 : 0 // see scales.cpp. New for the current file, the sliders start in the middle
        Row {
            id: row
            required property int index
            spacing: 4
            Layout.bottomMargin: 6
            ScaleValue { id: entry; file: scales.actions.file; number: row.index; Component.onCompleted: setRange() }
            Label { anchors.verticalCenter: parent.verticalCenter; width: 150; text: entry.name }
            PictureButton { picture: "zoom_out"; onClicked: entry.multiply(1 / 1.2) }
            Slider {
                anchors.verticalCenter: parent.verticalCenter
                width: 160
                value: entry.position
                onMoved: entry.position = value
                onPressedChanged: if (!pressed) entry.setRange()
            }
            PictureButton { picture: "zoom_in"; onClicked: entry.multiply(1.2) }
            PictureButton { picture: "zoom_all"; onClicked: entry.fit() }
        }
    }
    ActionButton { action: scales.actions.fitScales; panel: scales }
}
