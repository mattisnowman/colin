// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common

// An entry of a menu for an action, with its shortcut
MenuItem {
    id: item

    display: checkable ? AbstractButton.TextOnly : AbstractButton.TextBesideIcon
    Label {
        anchors { right: parent.right; rightMargin: item.padding; verticalCenter: parent.verticalCenter }
        text: Shortcuts.text((item.action as ProgramAction).keys)
        color: item.highlighted ? palette.highlightedText : palette.windowText
    }
}
