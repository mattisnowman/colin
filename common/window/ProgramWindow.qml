// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQml.Models
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Common

// The window of both programs: toolbar, the tabs below, and the questions about files.
// The programs add their actions, menus and pages
ApplicationWindow {
    id: window

    required property ProgramActions actions
    required property Component pages // of the model program, see its roles
    property alias toolBar: toolBar.data // with groups
    readonly property Program program: actions.program
    readonly property alias questions: fileQuestions

    width: 1200
    height: 800
    visible: true
    title: program.name

    flags: fileQuestions.isInBrowser ? Qt.Window | Qt.FramelessWindowHint : Qt.Window
    Component.onCompleted: {
        if (fileQuestions.isInBrowser)
            return showMaximized() // the page is the window
        const area = WindowSettings.area
        if (Application.screens.some(s => area.x >= s.virtualX && area.x < s.virtualX + s.width && area.y >= s.virtualY && area.y < s.virtualY + s.height)) {
            x = area.x
            y = area.y
        }
        if (area.width) {
            width = area.width
            height = area.height
        }
        if (WindowSettings.isMaximized && visible)
            showMaximized()
    }
    onClosing: close => {
        close.accepted = fileQuestions.canQuit()
        if (!close.accepted)
            return
        WindowSettings.isMaximized = visibility === Window.Maximized
        if (visibility === Window.Windowed)
            WindowSettings.area = Qt.rect(x, y, width, height)
        program.saveSettings()
    }
    FileQuestions { id: fileQuestions; program: window.program; onQuitWanted: window.close() }

    property int visibilityBefore: Window.Windowed
    Connections {
        target: window.actions.fullScreen
        function onToggled() {
            const on = window.actions.fullScreen.checked
            if (on)
                window.visibilityBefore = window.visibility
            window.visibility = on ? Window.FullScreen : window.visibilityBefore
        }
    }

    Item { // a Shortcut only waits for an open menu if it is in an item
        Shortcut { sequence: "Escape"; onActivated: window.actions.stop() }
        Instantiator {
            model: window.actions.all
            Shortcut {
                required property ProgramAction modelData
                sequence: modelData.keys
                enabled: modelData.enabled
                onActivated: modelData.trigger()
            }
        }
    }

    header: ToolBar { Flow { id: toolBar; width: parent.width } }
    footer: FileTabs { program: window.program; questions: window.questions }

    StackLayout {
        anchors.fill: parent
        currentIndex: window.program.current
        Repeater { model: window.program; delegate: window.pages }
    }
}
