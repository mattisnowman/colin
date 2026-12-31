// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common

// The names of the choices, with icons if they have some
ComboBox {
    id: box

    required property var choices // of objectModel
    function shownText() { return editable ? editText : currentText }

    model: choices.all
    textRole: "name"
    editable: choices.otherText
    currentIndex: choices.current
    delegate: ItemDelegate {
        required property int index
        required property var modelData
        width: ListView.view.width
        text: modelData.name.replace(/&/g, "&&")
        icon { source: modelData.icon ? Icons.path + modelData.icon : ""; color: "transparent" }
        highlighted: box.highlightedIndex === index
    }
    popup.width: Math.max(width, 190)
}
