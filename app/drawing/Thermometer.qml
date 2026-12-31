// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import Colin

// The value is chosen with the mouse or with change()
Item {
    id: thermometer

    required property real value
    signal chosen(real value)
    property real min
    property real max
    readonly property real highest: 15 // the places of max and min
    readonly property real lowest: 80
    readonly property real middle: 25

    onVisibleChanged: if (visible) {
        min = -40
        max = 40
        forceActiveFocus()
    }
    function change(step) {
        set(value + step)
        adjustLimits()
    }
    function set(wanted) { // whole degrees, the tens attract the value
        const ten = 10 * Math.round(wanted / 10)
        chosen(Math.abs(wanted - ten) < 2 ? ten : Math.trunc(wanted))
    }
    function adjustLimits() {
        max = Math.max(value > 0 ? value * 2 : -value / 2, 10)
        min = Math.min(value > 0 ? -value / 2 : value * 2, -10)
    }
    function place(temperature) {
        return lowest + (temperature - min) * (highest - lowest) / (max - min)
    }

    implicitWidth: 50
    implicitHeight: 120

    // a tube with a bulb at its end
    component Tube: Item {
        id: tube
        property real margin: 0
        property real end: 5 + margin
        property color color
        Rectangle { x: thermometer.middle - width / 2; y: tube.end; width: 18 - 2 * tube.margin; height: 98 - y; radius: width / 2; color: tube.color }
        Rectangle { x: thermometer.middle - width / 2; y: 98 - width / 2; width: 36 - 2 * tube.margin; height: width; radius: width / 2; color: tube.color }
    }
    component Mark: Rectangle {
        required property real temperature
        x: thermometer.middle - 9
        y: thermometer.place(temperature)
        width: 4
        height: 1
        color: ViewSettings.ink
        Text { x: 20; anchors.verticalCenter: parent.verticalCenter; text: String(parent.temperature).replace("-", "−"); color: ViewSettings.ink }
    }

    Tube { color: thermometer.activeFocus ? thermometer.palette.highlight : ViewSettings.ink }
    Tube { margin: 1.5; color: thermometer.palette.base }
    Tube { margin: 4; end: thermometer.place(thermometer.value); color: thermometer.value > 0 ? "#e0483e" : "#3b82f6" }
    Mark { temperature: thermometer.max }
    Mark { temperature: 0 }
    Mark { temperature: thermometer.min }
    Mark { temperature: thermometer.value }

    MouseArea {
        anchors.fill: parent
        onPositionChanged: mouse => {
            const y = Math.max(thermometer.highest, Math.min(mouse.y, thermometer.lowest))
            thermometer.set(thermometer.min + (y - thermometer.lowest) * (thermometer.max - thermometer.min) / (thermometer.highest - thermometer.lowest))
        }
        onPressed: mouse => positionChanged(mouse)
        onReleased: thermometer.adjustLimits()
        onWheel: wheel => thermometer.change(wheel.angleDelta.y > 0 ? 10 : -10)
    }
}
