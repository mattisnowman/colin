// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Shapes
import Common

// A frame, a line, or lines through the mouse with its coordinates
Item {
    id: view

    required property mouseMarks marks
    required property color ink
    readonly property point from: marks.from
    readonly property point to: marks.to
    clip: true

    Shape {
        visible: view.marks.isFrame
        ShapePath {
            strokeColor: "#ff8a00"
            strokeWidth: 1
            strokeStyle: view.marks.isDashed ? ShapePath.DashLine : ShapePath.SolidLine
            fillGradient: LinearGradient {
                x1: view.from.x
                y1: view.from.y
                x2: view.to.x
                y2: view.to.y
                GradientStop { position: 0; color: "#64ff8a00" }
                GradientStop { position: 1; color: "#6478344b" }
            }
            PathPolyline { path: [view.from, Qt.point(view.to.x, view.from.y), view.to, Qt.point(view.from.x, view.to.y), view.from] }
        }
    }
    Shape {
        visible: view.marks.isLine
        preferredRendererType: Shape.CurveRenderer
        ShapePath {
            strokeColor: view.ink
            strokeWidth: 1
            strokeStyle: ShapePath.DashLine
            capStyle: ShapePath.FlatCap
            PathPolyline { path: [view.from, view.to] }
        }
    }

    component Coordinate: TipPanel {
        id: panel
        required property string text
        width: label.implicitWidth + 12
        height: label.implicitHeight + 4
        Label { id: label; anchors.centerIn: parent; text: panel.text }
    }
    Item {
        visible: view.marks.x !== ""
        Rectangle { x: view.to.x; width: 1; height: view.height; color: view.ink }
        Rectangle { y: view.to.y; width: view.width; height: 1; color: view.ink }
        Rectangle { x: view.to.x - 3; y: view.to.y - 3; width: 7; height: 7; color: "transparent"; border.color: view.ink }
        Coordinate { x: view.to.x + 4; y: 4; text: view.marks.x }
        Coordinate { x: 4; y: view.to.y - 4 - height; text: view.marks.y }
    }
}
