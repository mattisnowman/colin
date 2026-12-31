// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls

// Asks which of the changed files should be saved before the program quits
Dialog {
    id: dialog

    property var files: []
    signal chosen(var files) // to save

    parent: Overlay.overlay
    anchors.centerIn: parent
    modal: true
    width: 400
    title: qsTr("save changed files?")
    contentItem: Column {
        Repeater {
            id: checks
            model: dialog.files
            CheckBox { required property var modelData; text: modelData.name; checked: true }
        }
    }
    footer: DialogButtonBox {
        Button { text: qsTr("save selected"); DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole }
        Button { text: qsTr("quit without saving"); DialogButtonBox.buttonRole: DialogButtonBox.DestructiveRole }
        Button { text: qsTr("don't quit"); DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
    }
    onAccepted: chosen(files.filter((f, i) => (checks.itemAt(i) as CheckBox).checked))
    onDiscarded: {
        close()
        chosen([])
    }
}
