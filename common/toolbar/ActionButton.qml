// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts
import Common

// An action in a panel, a click closes the panel
PictureButton {
    required property DropDown panel

    picture: (action as ProgramAction).picture
    Layout.fillWidth: true
    focusPolicy: Qt.TabFocus
    onClicked: panel.close()
}
