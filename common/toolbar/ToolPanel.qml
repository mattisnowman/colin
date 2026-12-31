// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts
import Common

// The choices for a button of the toolbar. Several switches can be on, the panel stays open after a click
DropDown {
    id: panel

    property list<Choice> choices
    required property int chosen // the value of the choice, or the sum of the switches that are on
    property bool areSwitches: false
    property bool isOff: false // gray but still visible
    signal clicked(int value)

    Repeater {
        model: panel.choices
        PictureButton {
            required property Choice modelData
            Layout.fillWidth: true
            focusPolicy: Qt.TabFocus
            pictureSize: 32
            picture: modelData.picture
            text: modelData.text
            checked: panel.areSwitches ? (panel.chosen & modelData.value) === modelData.value : panel.chosen === modelData.value
            enabled: !panel.isOff
            isGray: panel.isOff || panel.areSwitches && !checked
            onClicked: {
                if (!panel.areSwitches)
                    panel.close()
                panel.clicked(modelData.value)
            }
        }
    }

    component Choice: QtObject {
        required property int value
        required property string text
        property string picture
    }
}
