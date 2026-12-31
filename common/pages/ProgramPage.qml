// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls

// The pages without a file, like the settings: all have the same margins, are white
// like paper, and scroll if the window is too small
ScrollView {
    id: page

    default property alias content: column.data
    readonly property int rowSpacing: 6

    background: Rectangle { color: page.palette.base }
    leftPadding: 40
    rightPadding: 40
    contentHeight: column.height + 20
    contentWidth: Math.max(availableWidth, 620) // the widest row
    Column {
        id: column
        width: page.contentWidth
        spacing: page.rowSpacing
    }
}
