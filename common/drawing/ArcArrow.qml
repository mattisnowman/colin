// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Shapes

// A part of a circle with a head at its end, the angles are counter-clockwise
Shape {
    id: arrow

    required property color color
    required property real radius
    required property real start
    required property real span
    property real thickness: 1
    readonly property real end: (start + span) * Math.PI / 180

    preferredRendererType: Shape.CurveRenderer
    ShapePath {
        strokeWidth: arrow.thickness
        strokeColor: arrow.color
        fillColor: "transparent"
        PathAngleArc { radiusX: arrow.radius; radiusY: arrow.radius; startAngle: -arrow.start; sweepAngle: -arrow.span }
    }
    Arrow {
        x: arrow.radius * Math.cos(arrow.end)
        y: -arrow.radius * Math.sin(arrow.end)
        rotation: -arrow.start - arrow.span - 90
        color: arrow.color
        thickness: arrow.thickness
    }
}
