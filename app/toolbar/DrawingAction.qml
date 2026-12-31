// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import Common
import Colin

// A tool for the drawing, one of them is always active. Its panel can change what it draws
ProgramAction {
    required property int tool

    checkable: true
    picture: ViewSettings.toolIcon(tool)
    onTriggered: ViewSettings.startTool(tool)
}
