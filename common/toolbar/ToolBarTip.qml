// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common

// The tooltip of the toolbar: what an action does and its shortcut
ToolTip {
    id: tip

    required property ProgramAction action
    readonly property var keys: action.name === "move" ? Shortcuts.standard("Esc") : action.keys // it ends all other tools

    x: 0
    y: parent.height
    margins: 0 // stays in the window
    padding: 14
    background: TipPanel {}
    contentItem: Column {
        spacing: 10
        Row {
            spacing: 12
            Icon { width: 40; name: tip.action.picture }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: tip.action.title
                font.bold: true
                font.pointSize: description.font.pointSize * 1.25
            }
        }
        Label { id: description; width: 320; wrapMode: Text.WordWrap; text: tip.action.description }
        Item {
            visible: Shortcuts.text(tip.keys)
            width: 320
            height: picture.height
            Label { anchors.verticalCenter: parent.verticalCenter; enabled: false; text: qsTr("shortcut") + ":" }
            Picture {
                id: picture
                anchors.right: parent.right
                width: implicitWidth
                height: implicitHeight
                pixmap: Shortcuts.picture(tip.keys)
            }
        }
    }
}
