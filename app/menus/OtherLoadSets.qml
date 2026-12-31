// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import Common
import Colin

// To add a load set to a combination
FormMenu {
    id: menu

    required property CombinationObject combination

    title: qsTr("add load set")
    enabled: combination.otherLoadSets.length > 0
    Repeater {
        model: menu.combination.otherLoadSets
        PictureItem {
            required property var modelData
            text: modelData.name.replace(/&/g, "&&")
            picture: modelData.icon
            onTriggered: menu.combination.addLoadSet(modelData.number)
        }
    }
}
