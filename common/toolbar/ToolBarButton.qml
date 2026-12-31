// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common

// An action of the toolbar. Some have a panel below an arrow, or do nothing but open it
Row {
    id: item

    required property ProgramAction action
    property DropDown panel: null
    property bool onlyPanel: false

    component Tool: ToolButton {
        height: 30
        padding: 3
        focusPolicy: Qt.NoFocus
    }
    Tool {
        id: button
        action: item.action
        display: item.onlyPanel ? AbstractButton.TextBesideIcon : AbstractButton.IconOnly
        text: "▾" // instead of the one of the action
        spacing: 0
        icon { width: 24; height: 24 }
        onClicked: tip.close()
    }
    Tool {
        visible: item.panel && !item.onlyPanel
        width: 14
        padding: 0
        text: "▾"
        enabled: button.enabled
        onClicked: item.panel.open()
    }
    ToolBarTip { id: tip; parent: button; action: item.action; visible: button.hovered && item.action.description && !item.panel?.visible }
    Connections { target: item.action; enabled: item.onlyPanel; function onTriggered() { item.panel.open() } }
}
