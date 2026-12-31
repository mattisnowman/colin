// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common

// A button that is only as large as its icon and text
Button {
    id: button

    property string picture
    property int pictureSize: 18
    property bool isGray: !enabled

    padding: 4
    implicitWidth: implicitContentWidth + 2 * padding
    implicitHeight: implicitContentHeight + 2 * padding
    hoverEnabled: true // on every system, some explain themselves
    focusPolicy: Qt.NoFocus // a click leaves it in the drawing
    Keys.onReturnPressed: click()
    Keys.onEnterPressed: click()

    HoverHandler { cursorShape: Qt.ArrowCursor }
    contentItem: Row {
        enabled: !button.isGray
        spacing: 8
        Icon { name: button.picture; width: button.pictureSize }
        Label { anchors.verticalCenter: parent.verticalCenter; visible: text; rightPadding: 4; text: button.text }
    }
}
