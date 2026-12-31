// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick

// A formula, a|b has a line in between and its sign in front of it
Column {
    id: fraction

    required property string text
    required property font font
    required property color color
    readonly property bool isNegative: text.startsWith("−") && text.includes("|")
    readonly property list<string> parts: (isNegative ? text.slice(1) : text).split("|")

    component Part: Text {
        anchors.horizontalCenter: parent?.horizontalCenter
        textFormat: Text.RichText
        font: fraction.font
        color: fraction.color
    }
    Part { text: fraction.parts[0] }
    Rectangle {
        visible: fraction.parts.length > 1
        width: fraction.width
        height: 1
        color: fraction.color
        Text { visible: fraction.isNegative; anchors { right: parent.left; rightMargin: 3; verticalCenter: parent.verticalCenter } text: "−"; font: fraction.font; color: fraction.color }
    }
    Part { visible: fraction.parts.length > 1; text: fraction.parts[1] ?? "" }
}
