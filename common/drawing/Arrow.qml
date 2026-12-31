// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Shapes

// To the right
Shape {
    id: arrow

    required property color color
    property real length: 8
    property real thickness: 1
    readonly property real neck: length - 8

    preferredRendererType: Shape.CurveRenderer
    transformOrigin: Item.TopLeft
    ShapePath {
        strokeWidth: arrow.thickness
        strokeColor: arrow.color
        fillColor: arrow.color
        joinStyle: ShapePath.RoundJoin
        PathPolyline { path: [Qt.point(0, 0), Qt.point(arrow.neck, 0), Qt.point(arrow.neck, 3), Qt.point(arrow.length, 0), Qt.point(arrow.neck, -3), Qt.point(arrow.neck, 0)] }
    }
}
