// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Common

// The open files and other pages, below them
RowLayout {
    id: row

    required property Program program
    required property FileQuestions questions

    TabBar {
        id: bar
        Layout.fillWidth: true
        Layout.maximumWidth: count * 170
        position: TabBar.Footer
        currentIndex: row.program.current
        Repeater {
            model: row.program
            TabButton {
                id: tab
                required property int index
                required property string title
                required property string page
                required property ProgramFile file // null for another page
                text: title.replace(/&/g, "&&")
                icon { source: page ? "" : Icons.path + row.program.fileIcon; color: "transparent" }
                rightPadding: closer.width
                onClicked: row.program.show(index)
                TabTool { id: closer; anchors.right: parent.right; name: "close"; onClicked: row.questions.closeTab(tab.index, tab.file) }
            }
        }
    }
    TabTool { name: "plus"; onClicked: row.program.newFile() }
    Item { Layout.fillWidth: true }
    Icon { name: row.program.icon }
    Label { Layout.rightMargin: 10; text: "[" + row.program.name + "]"; font.pixelSize: 20 }

    component TabTool: ToolButton {
        property string name
        focusPolicy: Qt.NoFocus
        icon { source: Icons.path + name + (hovered ? "_on" : ""); color: "transparent"; width: 12; height: 12 }
    }
}
