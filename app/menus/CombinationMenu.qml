// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick.Controls
import Common
import Colin

ObjectMenu {
    id: objectMenu

    object: CombinationObject { id: shown; file: objectMenu.file }

    PictureItem { text: qsTr("new combination"); onTriggered: objectMenu.file.addCombination() }
    MenuSeparator {}
    PictureItem { text: qsTr("show results"); checkable: true; checked: shown.isActive; onTriggered: shown.toggle() }
    OtherLoadSets { combination: shown }
    MenuSeparator {}
    PictureItem { text: qsTr("delete"); onTriggered: shown.remove() }
}
