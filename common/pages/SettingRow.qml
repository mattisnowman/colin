// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls

// A name and a list with the choices
Row {
    id: row

    property alias name: text.text
    default property alias label: label.data        // instead of the name
    required property var choices                   // their names
    property var values: choices.map((name, i) => i)
    required property var value
    signal chosen(var value)

    Item {
        id: label
        width: 150
        height: 28
        Label { id: text; height: parent.height; verticalAlignment: Text.AlignVCenter }
    }
    ComboBox {
        width: 200
        height: 28
        model: row.choices
        currentIndex: row.values.indexOf(row.value)
        onActivated: i => row.chosen(row.values[i])
    }
}
