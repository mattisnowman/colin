// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import Common

// What the user can do in both programs, each one adds its own actions
QtObject {
    id: actions

    required property Program program
    required property FileQuestions questions
    required property ProgramAction move // the tool that is active without another one
    property list<ProgramAction> all
    Component.onCompleted: all = Object.values(this).filter(a => a instanceof ProgramAction)

    readonly property ProgramAction newFile: ProgramAction {
        name: "new"
        text: qsTr("new")
        standardKeys: StandardKey.New
        onTriggered: actions.program.newFile()
    }
    readonly property ProgramAction open: ProgramAction {
        name: "open"
        text: qsTr("open")
        picture: "open"
        standardKeys: StandardKey.Open
        onTriggered: actions.questions.open()
    }
    readonly property ProgramAction save: ProgramAction {
        name: "save"
        text: qsTr("save")
        picture: "save"
        standardKeys: StandardKey.Save
        enabled: actions.program.showsFile
        onTriggered: actions.questions.save(actions.program.file)
    }
    readonly property ProgramAction saveAs: ProgramAction {
        name: "saveas"
        text: qsTr("save as")
        standardKeys: StandardKey.SaveAs
        enabled: actions.program.showsFile
        onTriggered: actions.questions.saveAs(actions.program.file)
    }
    readonly property ProgramAction closeTab: ProgramAction {
        name: "closetab"
        text: qsTr("close tab")
        standardKeys: qsTr("Ctrl+W", "action | close tab")
        onTriggered: actions.questions.closeTab(actions.program.current, actions.program.showsFile ? actions.program.file : null)
    }
    readonly property ProgramAction nextTab: ProgramAction {
        name: "nexttab"
        text: qsTr("next tab")
        standardKeys: StandardKey.NextChild
        onTriggered: actions.showNext(1)
    }
    readonly property ProgramAction previousTab: ProgramAction {
        name: "previoustab"
        text: qsTr("previous tab")
        standardKeys: StandardKey.PreviousChild
        onTriggered: actions.showNext(-1)
    }
    function showNext(step) {
        const count = program.rowCount()
        program.show((program.current + step + count) % count)
    }
    readonly property ProgramAction settings: ProgramAction {
        name: "settings"
        text: qsTr("settings")
        picture: "settings"
        standardKeys: qsTr("Ctrl+,", "action | settings")
        onTriggered: actions.program.showPage("settings", text)
    }
    readonly property ProgramAction quit: ProgramAction {
        name: "quit"
        text: qsTr("quit")
        picture: "close"
        standardKeys: StandardKey.Quit
        onTriggered: actions.questions.quitWanted()
    }

    readonly property var steps: program.file.undoStack
    readonly property ProgramAction undo: ProgramAction {
        name: "undo"
        title: qsTr("undo")
        text: (title + " " + actions.steps.undoText).trim()
        description: enabled ? actions.steps.undoText : qsTr("Nothing to undo.")
        picture: "undo"
        standardKeys: StandardKey.Undo
        enabled: actions.program.showsFile && actions.steps.canUndo
        onTriggered: actions.steps.undo()
    }
    readonly property ProgramAction redo: ProgramAction {
        name: "redo"
        title: qsTr("redo")
        text: (title + " " + actions.steps.redoText).trim()
        description: enabled ? actions.steps.redoText : qsTr("Nothing to redo.")
        picture: "redo"
        standardKeys: StandardKey.Redo
        enabled: actions.program.showsFile && actions.steps.canRedo
        onTriggered: actions.steps.redo()
    }

    readonly property ProgramAction fullScreen: ProgramAction {
        name: "fullscreen"
        text: qsTr("full screen")
        standardKeys: "F11"
        checkable: true
    }
    readonly property ProgramAction sideBar: ProgramAction {
        name: "tree"
        text: qsTr("side bar")
        picture: "sidebar"
        enabled: actions.program.showsFile
        checkable: true
        checked: WindowSettings.showsSideBar
        onTriggered: WindowSettings.showsSideBar = checked
    }
    readonly property ProgramAction editInTree: ProgramAction {
        name: "editintree"
        text: qsTr("edit in the tree")
        standardKeys: "F2"
        enabled: actions.program.showsFile
        onTriggered: WindowSettings.showsSideBar = true // the tree does the rest
    }

    // cancels what was started, then ends the tool, then removes the selection
    function stop() {
        if (!program.showsFile || program.cancelStarted())
            return
        if (move.checked)
            program.deselectAll()
        else
            move.trigger()
    }
}
