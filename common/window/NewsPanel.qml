// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common

// News of the program in the lower right corner of the drawing, e.g. mistakes in the structure or in the
// cross section. Only visible if there are any, a click closes it until they change
TipPanel {
    id: panel

    property list<string> warnings
    property string title
    property string iconName
    property bool isOpen: false

    // the title alone has no icon and disappears after a while
    function show(newTitle, icon) {
        title = newTitle
        iconName = warnings.length ? icon : ""
        isOpen = true
        pause.restart()
    }
    onWarningsChanged: {
        if (warnings.length)
            show(qsTr("warnings"), "warning")
        else
            isOpen = false
    }

    visible: isOpen
    anchors { right: parent.right; bottom: parent.bottom; margins: 10 }
    width: Math.min(330, parent.width - 20)
    height: label.height + 20

    Rectangle { visible: panel.iconName === "error"; anchors.fill: parent; radius: panel.radius; color: Qt.rgba(224 / 255, 72 / 255, 62 / 255, 35 / 255) }
    Icon { x: 10; anchors.verticalCenter: parent.verticalCenter; name: panel.iconName }
    Label {
        id: label
        x: panel.iconName ? 44 : 10
        y: 10
        width: parent.width - x - 10
        wrapMode: Text.WordWrap
        textFormat: Text.RichText
        text: ["<b>" + panel.title + "</b>", ...panel.warnings].join("<br>")
    }
    MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: panel.isOpen = false }
    Timer { id: pause; interval: 4000; onTriggered: if (!panel.warnings.length) panel.isOpen = false }
}
