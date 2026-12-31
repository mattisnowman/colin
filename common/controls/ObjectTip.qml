// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common

// What is at the mouse in the drawing
MouseTip {
    id: tip

    required property objectTip found

    Row {
        spacing: 8
        Icon { name: tip.found.icon }
        Label { anchors.verticalCenter: parent.verticalCenter; text: tip.found.text }
    }
    Label { visible: text; text: tip.found.hint }
}
