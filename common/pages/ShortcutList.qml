// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Common

// The shortcuts of all actions. After a click the row waits for the new keys, the context menu restores the old ones
PageList {
    id: list

    required property list<ProgramAction> actions
    property ProgramAction waiting: null // gets the pressed keys
    property var pressed

    function waitFor(action) {
        pressed = Shortcuts.standard("")
        waiting = action
    }
    function assign(action, keys) {
        const text = Shortcuts.text(keys)
        question.action = action
        question.keys = keys
        question.user = text ? actions.find(a => a !== action && Shortcuts.text(a.keys) === text) ?? null : null
        if (question.user)
            question.open()
        else
            action.setKeys(keys)
    }

    rows: actions.map(a => ({name: a.title, icon: a.picture, values: [a]}))
    titles: [qsTr("shortcut")]
    onClicked: row => {
        forceActiveFocus()
        waitFor(actions[row])
    }
    onMenuWanted: menu.popup()
    onActiveFocusChanged: if (!activeFocus) waitFor(null)

    Keys.onShortcutOverride: event => event.accepted = waiting
    Keys.onPressed: event => {
        if (!waiting)
            return
        event.accepted = true
        const action = waiting, keys = Shortcuts.pressed(event.key, event.modifiers, event.text)
        if (Shortcuts.isModifier(event.key))
            return pressed = keys // the rest is still missing
        waitFor(null)
        if (event.modifiers === Qt.NoModifier && event.key === Qt.Key_Escape)
            return
        assign(action, event.modifiers === Qt.NoModifier && event.key === Qt.Key_Backspace ? Shortcuts.standard("") : keys)
    }
    Keys.onReleased: event => {
        if (waiting)
            pressed = Shortcuts.pressed(Qt.Key_unknown, event.modifiers, "")
    }

    value: Item {
        id: value
        width: list.otherWidth
        height: list.rowHeight
        required property ProgramAction modelData
        readonly property bool isWaiting: list.waiting === modelData
        readonly property var keys: isWaiting ? list.pressed : modelData.keys
        readonly property bool isEmpty: !Shortcuts.text(keys)
        Picture {
            visible: !value.isEmpty
            anchors.verticalCenter: parent.verticalCenter
            height: 24
            width: implicitWidth * height / Math.max(1, implicitHeight)
            pixmap: Shortcuts.picture(value.keys)
        }
        Label { visible: value.isWaiting && value.isEmpty; height: parent.height; verticalAlignment: Text.AlignVCenter; text: qsTr("press the new keys"); color: palette.text }
    }

    Menu {
        id: menu
        MenuItem {
            text: qsTr("restore")
            onTriggered: {
                const action = list.actions[list.selected]
                list.assign(action, Shortcuts.standard(action.standardKeys))
            }
        }
    }
    MessageDialog {
        id: question
        property ProgramAction action
        property var keys
        property ProgramAction user // has the keys already
        title: qsTr("shortcut in use")
        text: qsTr("The action \"%1\" already has this shortcut. Use it here instead?").arg(user?.title ?? "")
        buttons: MessageDialog.Yes | MessageDialog.No
        onButtonClicked: (button, role) => {
            if (button !== MessageDialog.Yes)
                return
            user.setKeys(Shortcuts.standard("")) // a shortcut of two actions starts none of them
            action.setKeys(keys)
        }
    }
}
