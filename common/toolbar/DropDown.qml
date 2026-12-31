// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The panels that drop from the buttons of the toolbar. The arrow keys and Enter work for its buttons
Popup {
    id: panel

    default property alias content: column.data

    y: parent?.height ?? 0
    padding: 8
    margins: 0 // stays in the window
    focus: true
    contentItem: ColumnLayout {
        id: column
        spacing: 2
        focus: true
        Keys.onDownPressed: Window.activeFocusItem.nextItemInFocusChain().forceActiveFocus(Qt.TabFocusReason) // visible
        Keys.onUpPressed: Window.activeFocusItem.nextItemInFocusChain(false).forceActiveFocus(Qt.TabFocusReason)
    }
}
