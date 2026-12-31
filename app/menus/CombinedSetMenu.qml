// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick.Controls
import Common
import Colin

// A load set in a combination
ObjectMenu {
    id: objectMenu

    property int part
    object: CombinationObject { id: shown; file: objectMenu.file }

    OtherLoadSets { combination: shown }
    MenuSeparator {}
    PictureItem { text: qsTr("delete"); enabled: objectMenu.part < shown.count; onTriggered: shown.removeLoadSet(objectMenu.part) }
}
