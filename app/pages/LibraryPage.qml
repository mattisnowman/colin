// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

// The page with the library. The beams of the open files know their material and cross
// section by the index, so nothing can be deleted while there are some
ProgramPage {
    id: page

    required property ColinProgram program

    Row {
        spacing: 50
        Repeater {
            model: page.program.library
            Column {
                id: part
                required property var modelData
                spacing: 6
                PageTitle { text: part.modelData.title }
                LibraryList { width: (page.contentWidth - 50) / 2; library: part.modelData; isRemovable: page.program.canCleanLibrary }
            }
        }
    }
    Label {
        width: parent.width
        wrapMode: Text.Wrap
        text: qsTr("Press the green plus to add a standard cross section or write in the new row to add a custom one. New beams get the bold ones, right click a row to change that.")
    }
    Row {
        width: parent.width
        spacing: 10
        PictureButton {
            id: unused
            enabled: page.program.canCleanLibrary
            text: qsTr("delete unused")
            picture: "close_on"
            focusPolicy: Qt.StrongFocus // an open cell is written before
            onClicked: page.program.deleteUnused()
        }
        Label {
            anchors.verticalCenter: parent.verticalCenter
            width: parent.width - unused.width - 10
            wrapMode: Text.Wrap
            text: qsTr("Keeps what recent files use. Deleting is only possible while all open files are new and empty.")
        }
    }
}
