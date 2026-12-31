// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick.Controls
import Common
import Colin

ObjectMenu {
    id: objectMenu

    signal colorWanted
    object: LoadSetObject { id: loadSet; file: objectMenu.file }

    PictureItem { text: qsTr("new load set"); onTriggered: objectMenu.file.addLoadSet() }
    MenuSeparator {}
    PictureItem { text: qsTr("color"); onTriggered: objectMenu.colorWanted() }
    PictureItem { text: qsTr("use for new loads"); checkable: true; checked: loadSet.isCurrent; enabled: !checked; onTriggered: loadSet.makeCurrent() }
    MenuSeparator {}
    PictureItem { text: qsTr("delete"); onTriggered: loadSet.remove() }
}
