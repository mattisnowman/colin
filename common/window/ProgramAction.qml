// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick.Controls
import Common

// Something the user can do, for the menus, the toolbar and the list with the shortcuts
Action {
    id: action

    required property string name  // never shown, the shortcut is saved with it
    property string title: text    // for the list, the text of undo and redo changes all the time
    property string description    // in the tooltip
    property string picture
    property var standardKeys: ""  // a standard key or a text
    property var keys: Shortcuts.chosen(name, standardKeys)
    function setKeys(now) {
        keys = now
        Shortcuts.choose(name, now)
    }

    icon { source: (enabled ? Icons.path : Icons.offPath) + picture; color: "transparent" }
    onTriggered: OpenFields.write()
}
