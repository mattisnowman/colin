// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls

// Asks for a text
Dialog {
    id: dialog

    property alias question: label.text
    property alias text: field.text
    property bool isPossible: text.length > 0

    parent: Overlay.overlay
    anchors.centerIn: parent
    modal: true
    focus: true
    width: 300
    standardButtons: Dialog.Ok | Dialog.Cancel
    Binding { target: dialog.standardButton(Dialog.Ok); property: "enabled"; value: dialog.isPossible }
    contentItem: Column {
        spacing: 8
        Label { id: label }
        TextField {
            id: field
            width: 200
            focus: true
            onActiveFocusChanged: if (activeFocus) selectAll()
            onAccepted: if (dialog.isPossible) dialog.accept()
        }
    }
}
