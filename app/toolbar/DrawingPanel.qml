// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import Common
import Colin

// To choose what a tool draws
ToolPanel {
    id: panel

    required property DrawingAction action
    property int always: 0 // on without any switch
    component Choice: ToolPanel.Choice { picture: ViewSettings.toolIcon(value) }

    chosen: action.tool
    onClicked: value => {
        action.tool = areSwitches ? (action.tool ^ value) | always : value
        action.trigger()
    }
}
