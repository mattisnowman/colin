// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// Buttons that stay together in a row of the toolbar. The last ones are on the right if all fit into a row
Item {
    id: group

    default property alias buttons: row.data
    readonly property real others: parent ? Array.from(parent.children).reduce((sum, c) => c === group ? sum : sum + c.implicitWidth, 0) : 0

    implicitWidth: row.implicitWidth
    width: Positioner.isLastItem ? Math.max(implicitWidth, parent.width - others) : implicitWidth
    height: 34
    Row {
        id: row
        anchors { right: parent.right; verticalCenter: parent.verticalCenter }
        spacing: 2
    }
}
