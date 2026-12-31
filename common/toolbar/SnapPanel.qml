// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common

// What the mouse snaps to, and from how far
ToolPanel {
    id: panel

    required property Program program

    areSwitches: true
    chosen: program.snaps
    isOff: !program.isSnapping
    onClicked: value => program.snaps ^= value
    Row {
        spacing: 6
        Label { anchors.verticalCenter: parent.verticalCenter; text: qsTr("range") }
        Slider { width: 100; from: 10; to: 50; stepSize: 1; enabled: !panel.isOff; value: panel.program.snapRange; onMoved: panel.program.snapRange = value }
        Label { anchors.verticalCenter: parent.verticalCenter; width: 36; text: panel.program.snapRange + " px"; horizontalAlignment: Text.AlignRight }
    }
}
