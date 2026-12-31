// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import Common

// The grid, its scale and the coordinate system
Rectangle {
    id: background

    required property drawingGrid grid
    property bool isUpwards: false // the second axis, otherwise it goes down and there is a rotation
    readonly property real step: grid.cell * grid.zoom
    readonly property int smallestStep: 20

    clip: true
    color: grid.background

    component Line: Rectangle { width: 1; height: 1; color: background.grid.lines }
    Repeater {
        model: Math.ceil(background.width / background.smallestStep) + 1
        delegate: Line { required property int index; x: background.grid.origin.x % background.step + index * background.step; height: background.height; visible: x < background.width }
    }
    Repeater {
        model: Math.ceil(background.height / background.smallestStep) + 1
        delegate: Line { required property int index; y: background.grid.origin.y % background.step + index * background.step; width: background.width; visible: y < background.height }
    }

    Item {
        x: background.grid.origin.x
        y: background.grid.origin.y
        Arrow { x: -10; length: 58; color: Axis.colors[0] }
        Arrow { y: background.isUpwards ? 10 : -10; rotation: background.isUpwards ? -90 : 90; length: 58; color: Axis.colors[1] }
        ArcArrow { visible: !background.isUpwards; radius: 30; start: -45; span: 90; color: Axis.colors[2] }
    }

    // a bracket as long as a cell
    component Bracket: Rectangle { width: 2; height: 7; color: background.grid.ink }
    Bracket { x: 9; y: 12 }
    Bracket { x: 9; y: 17; width: background.step + 2; height: 2 }
    Bracket { x: 9 + background.step; y: 12 }
    Text {
        function lengthText(meters) {
            const units = [[1000, " km"], [1, " m"], [0.01, " cm"], [0.001, " mm"]]
            const unit = units.find(u => meters >= 0.99 * u[0])
            return unit && meters < 1e6 ? Math.round(meters / unit[0]) + unit[1] : meters.toExponential(0) + " m"
        }
        x: 18 + background.step
        y: 15 - height / 2
        text: lengthText(background.grid.cell)
        color: background.grid.ink
    }

    Rectangle { anchors.fill: parent; color: "transparent"; border.color: "darkgray" } // seen on light and dark backgrounds
}
