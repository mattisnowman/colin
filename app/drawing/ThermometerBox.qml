// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import Common
import Colin

// To choose the temperature of the beam that was clicked. Enter or a click on another one takes it
Item {
    id: box

    required property StructureView view

    visible: view.asksTemperature
    x: Math.max(0, Math.min(Math.round(view.heatedPlace.x) - 25, parent.width - width))
    y: Math.max(0, Math.min(Math.round(view.heatedPlace.y) - 120, parent.height - height))
    width: 100
    height: 120

    Thermometer {
        id: thermometer
        value: box.view.temperature
        onChosen: value => box.view.temperature = value
        Keys.onPressed: event => {
            if (event.key === Qt.Key_Up || event.key === Qt.Key_Down)
                change(event.key === Qt.Key_Up ? 10 : -10)
            else if (event.key === Qt.Key_Left || event.key === Qt.Key_Right)
                box.view.isDifference = !box.view.isDifference
            else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
                box.view.addTemperature()
            else
                return
            event.accepted = true
        }
    }
    PictureButton {
        anchors { right: parent.right; bottom: parent.bottom }
        padding: 9
        pictureSize: 32
        picture: ViewSettings.temperatureIcon(box.view.isDifference)
        onClicked: box.view.isDifference = !box.view.isDifference
    }
}
