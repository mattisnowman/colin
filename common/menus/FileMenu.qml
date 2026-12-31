// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common

// The first menu
Menu {
    id: fileMenu

    required property ProgramActions actions

    title: qsTr("&file")
    width: 260
    delegate: PictureItem {}
    ActionItem { action: fileMenu.actions.newFile }
    ActionItem { action: fileMenu.actions.open }
    Menu {
        title: qsTr("open recent")
        width: 420
        enabled: fileMenu.actions.program.recentFiles.length
        Repeater {
            model: fileMenu.actions.program.recentFiles
            MenuItem {
                required property string modelData
                text: modelData.replace(/&/g, "&&")
                onTriggered: Qt.callLater(fileMenu.actions.program.openPath, modelData) // it removes this entry, the menu has to close before
            }
        }
    }
    MenuSeparator {}
    ActionItem { action: fileMenu.actions.save }
    ActionItem { action: fileMenu.actions.saveAs }
    MenuSeparator {}
    ActionItem { action: fileMenu.actions.closeTab }
    ActionItem { action: fileMenu.actions.quit }
}
