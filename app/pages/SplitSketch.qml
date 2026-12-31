// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Shapes
import Colin

// K · u = p + r, divided into the free parts and the ones locked by the supports
Row {
    id: sketch

    required property CalculationPart modelData
    required property font font
    readonly property color ink: palette.text
    readonly property int cell: 2 * metrics.height

    visible: modelData.isVisible

    FontMetrics { id: metrics; font: sketch.font }

    component Name: Text {
        anchors.centerIn: parent
        textFormat: Text.RichText
        font: sketch.font
        color: sketch.ink
    }
    component Sign: Item {
        property alias text: name.text
        width: 28
        height: 2 * sketch.cell
        Name { id: name }
    }
    component Divider: ShapePath {
        strokeColor: sketch.ink
        strokeWidth: 1
        strokeStyle: ShapePath.DashLine
        capStyle: ShapePath.FlatCap
        fillColor: "transparent"
    }
    component Parts: Grid {
        id: parts
        required property list<string> names
        columns: names.length / 2
        Repeater {
            model: parts.names
            delegate: Rectangle {
                required property string modelData
                required property int index
                width: sketch.cell
                height: width
                color: index === 0 ? "transparent" : Qt.alpha(sketch.ink, 0.09)
                Name { text: parent.modelData }
            }
        }
    }
    component Divided: Item {
        id: divided
        property alias names: parts.names
        width: parts.width
        height: parts.height
        Parts { id: parts }
        Shape {
            preferredRendererType: Shape.CurveRenderer
            Divider { startY: sketch.cell; PathLine { x: divided.width; y: sketch.cell } }
            Divider { startX: sketch.cell; PathLine { x: sketch.cell; y: divided.height } }
        }
        Brackets { anchors.fill: parent }
    }

    Divided { names: ["<i>K</i><sub>ff</sub>", "<i>K</i><sub>fs</sub>", "<i>K</i><sub>sf</sub>", "<i>K</i><sub>ss</sub>"] }
    Sign { text: "·" }
    Divided { names: ["<i>u</i><sub>f</sub>", "<i>u</i><sub>s</sub>"] }
    Sign { text: "=" }
    Divided { names: ["<i>p</i><sub>f</sub>", "<i>p</i><sub>s</sub>"] }
    Sign { text: "+" }
    Divided { names: ["0", "<i>r</i>"] }
}
