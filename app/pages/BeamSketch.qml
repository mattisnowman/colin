// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Common
import Colin

// The directions at both ends of a beam
Item {
    id: sketch

    required property CalculationPart modelData
    required property font font
    readonly property color ink: palette.text
    readonly property color pale: Qt.alpha(ink, 0.5)

    visible: modelData.isVisible
    implicitWidth: 280
    implicitHeight: 155

    component Name: Text {
        required property point middle
        x: middle.x - width / 2
        y: middle.y - height / 2
        textFormat: Text.RichText
        font: sketch.font
        color: sketch.ink
    }
    component Line: ShapePath {
        strokeWidth: 1
        strokeColor: sketch.pale
        fillColor: "transparent"
    }
    component Direction: Arrow { length: 42; thickness: 2 }
    component End: Item {
        id: end
        required property string name
        y: 60
        Direction { color: Axis.colors[0] }
        Direction { color: Axis.colors[1]; rotation: 90 }
        ArcArrow { radius: 24; start: 25; span: 130; thickness: 2; color: Axis.colors[2] }
        Name { middle: Qt.point(49, -16); text: "<i>u</i><sub>" + end.name + "</sub>"; color: Axis.colors[0] }
        Name { middle: Qt.point(19, 36); text: "<i>w</i><sub>" + end.name + "</sub>"; color: Axis.colors[1] }
        Name { middle: Qt.point(0, -42); text: "<i>φ</i><sub>" + end.name + "</sub>"; color: Axis.colors[2] }
        Rectangle { x: -5; y: -5; width: 10; height: 10; radius: 5; color: sketch.palette.base; border { color: sketch.ink; width: 1.5 } }
    }

    Shape {
        preferredRendererType: Shape.CurveRenderer
        Line { startX: 30; startY: 60; PathLine { x: 210; y: 60 } }
        Line {
            strokeWidth: 3
            strokeColor: sketch.ink
            startX: 30
            startY: 60
            PathQuad { x: 210; y: 60; controlX: 120; controlY: sketch.modelData.isDeformed ? 87 : 60 }
        }
        Line { startX: 30; startY: 120; PathLine { x: 210; y: 120 } }
        Line { startX: 26; startY: 124; PathLine { x: 34; y: 116 } }
        Line { startX: 206; startY: 124; PathLine { x: 214; y: 116 } }
    }
    Name { middle: Qt.point(120, 132); text: "<i>l</i>"; color: sketch.pale }
    End { x: 30; name: "l" }
    End { x: 210; name: "r" }
}
