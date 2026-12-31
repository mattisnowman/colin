// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common

// The page with the calculation: squared paper that is scrolled
Flickable {
    id: page

    property real position: 0 // that the user wants, the page can be too short for it for a while
    readonly property real end: Math.max(0, contentHeight - height)
    onEndChanged: contentY = Math.min(position, end)
    onContentYChanged: if (moving || bar.pressed) position = contentY
    function scrollTo(y) {
        position = Math.max(0, Math.min(y, end))
        contentY = position
    }

    clip: true
    contentWidth: width
    boundsBehavior: Flickable.StopAtBounds
    ScrollBar.vertical: ScrollBar { id: bar; policy: ScrollBar.AlwaysOn } // the heights depend on the width

    readonly property int square: 20
    component Line: Rectangle { implicitWidth: 1; implicitHeight: 1; color: Qt.alpha(palette.highlight, 0.12) }
    Rectangle {
        id: paper
        y: Math.floor(page.contentY / page.square) * page.square
        width: page.width
        height: page.height + page.square
        color: palette.base
        Repeater {
            model: Math.ceil(page.width / page.square)
            delegate: Line { required property int index; x: index * page.square; height: paper.height }
        }
        Repeater {
            model: Math.ceil(page.height / page.square) + 1
            delegate: Line { required property int index; y: index * page.square; width: paper.width }
        }
    }
}
