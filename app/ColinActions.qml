// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

// What the user can do in Colin
ProgramActions {
    id: actions

    readonly property ColinProgram colinProgram: ColinProgram {}
    readonly property ColinFile file: colinProgram.file
    program: colinProgram
    sideBar.description: qsTr("Show or hide the list of all nodes, beams and loads, and the steps of the calculation.")

    component FileAction: ProgramAction { enabled: actions.colinProgram.showsFile }
    component Tool: DrawingAction { enabled: actions.colinProgram.showsFile; ActionGroup.group: actions.tools }
    component Theory: FileAction { checkable: true; ActionGroup.group: actions.theories }
    readonly property ActionGroup tools: ActionGroup {}
    readonly property ActionGroup theories: ActionGroup {}

    // clipboard
    readonly property ProgramAction copy: FileAction {
        name: "copy"
        text: qsTr("copy")
        description: qsTr("Copy the selection to the clipboard.")
        picture: "copy"
        standardKeys: StandardKey.Copy
        onTriggered: actions.file.copy()
    }
    readonly property ProgramAction copyWithBase: FileAction {
        name: "copybase"
        text: qsTr("copy with base point")
        picture: "copy"
        standardKeys: qsTr("Ctrl+Shift+C", "action | copy with base point")
        onTriggered: ViewSettings.askBasePoint(false)
    }
    readonly property ProgramAction cut: FileAction {
        name: "cut"
        text: qsTr("cut")
        description: qsTr("Move the selection to the clipboard.")
        picture: "cut"
        standardKeys: StandardKey.Cut
        onTriggered: actions.file.cut()
    }
    readonly property ProgramAction cutWithBase: FileAction {
        name: "cutbase"
        text: qsTr("cut with base point")
        picture: "cut"
        standardKeys: qsTr("Ctrl+Shift+X", "action | cut with base point")
        onTriggered: ViewSettings.askBasePoint(true)
    }
    readonly property ProgramAction paste: FileAction {
        name: "paste"
        text: qsTr("paste")
        description: qsTr("Paste from the clipboard. Click in the drawing to choose the position.")
        picture: "paste"
        standardKeys: StandardKey.Paste
        onTriggered: actions.file.paste()
    }

    // selection
    readonly property ProgramAction selectAll: FileAction {
        name: "selectall"
        text: qsTr("select all")
        standardKeys: StandardKey.SelectAll
        onTriggered: actions.file.selectAll()
    }
    readonly property ProgramAction invertSelection: FileAction {
        name: "invert"
        text: qsTr("invert selection")
        standardKeys: qsTr("Ctrl+I", "action | invert selection")
        onTriggered: actions.file.invertSelection()
    }
    readonly property ProgramAction deselectAll: FileAction {
        name: "deselect"
        text: qsTr("deselect all")
        standardKeys: qsTr("Ctrl+Shift+A", "action | deselect")
        onTriggered: actions.colinProgram.deselectAll()
    }
    readonly property ProgramAction deleteSelection: FileAction {
        name: "delete"
        text: qsTr("delete")
        standardKeys: StandardKey.Delete
        onTriggered: actions.file.deleteSelection()
    }

    // tools
    readonly property DrawingAction nodes: Tool {
        name: "nodes"
        text: qsTr("nodes")
        description: qsTr("Click where you want a new node. On a beam it splits the beam, on a crossing it connects both beams. Exact coordinates can be entered in the side bar.")
        standardKeys: qsTr("Ctrl+K", "Action | drawNode")
        tool: Draw.DrawNode
    }
    readonly property DrawingAction beams: Tool {
        name: "beams"
        text: qsTr("beams")
        description: qsTr("Click on the start and on the end, the next beam continues from there until you press Esc. Where there is no node, a new one is added.")
        standardKeys: qsTr("Ctrl+F", "Action | drawBeam")
        tool: Draw.DrawBeam
    }
    readonly property DrawingAction supports: Tool {
        name: "supports"
        text: qsTr("supports")
        description: qsTr("Click on a node to support it. Click on the arrow to choose which directions are locked. The context menu of the node has the angle and the springs of the support.")
        standardKeys: qsTr("Ctrl+B", "Action | drawBearing")
        tool: Draw.DrawSupportHV
    }
    readonly property DrawingAction hinges: Tool {
        name: "hinges"
        text: qsTr("hinges")
        description: qsTr("Click on a beam near its end. In the middle, the beam is split and gets a hinge there. Click on the arrow to choose which force the hinge does not transfer.")
        standardKeys: qsTr("Ctrl+J", "Action | drawHinge")
        tool: Draw.DrawJointM
    }
    readonly property DrawingAction loads: Tool {
        name: "loads"
        text: qsTr("loads")
        description: qsTr("Click on a node or a beam, and then a second time to set the size and the direction. Click on the arrow for moments, line loads, temperatures and forced displacements.")
        standardKeys: qsTr("Ctrl+L", "Action | drawLoad")
        tool: Draw.DrawNLoad
    }
    move: Tool {
        name: "move"
        text: qsTr("move")
        description: qsTr("Drag nodes and loads to move them, or the background to move the view. The mouse wheel zooms.")
        tool: Draw.DrawMove
        checked: true
    }
    readonly property DrawingAction select: Tool {
        name: "select"
        text: qsTr("select")
        description: qsTr("Click on an object or drag a frame around several. Keep Ctrl pressed to add to the selection. Del deletes it.")
        standardKeys: qsTr("Ctrl+D", "action | select")
        tool: Draw.DrawSelect
    }
    readonly property DrawingAction zoom: Tool {
        name: "zoom"
        text: qsTr("zoom")
        description: qsTr("Drag a frame around the area you want to see. Click on the arrow to zoom in or out with a click instead.")
        tool: Draw.DrawZoomRect
    }

    // view
    readonly property ProgramAction zoomAll: FileAction {
        name: "zoomall"
        text: qsTr("zoom all")
        description: qsTr("Show the entire structure in all viewports.")
        picture: "zoom_all"
        standardKeys: qsTr("Ctrl+E", "action | zoom all")
        onTriggered: actions.file.zoomAll()
    }
    readonly property ProgramAction scales: FileAction {
        name: "scaleforces"
        text: qsTr("scale forces")
        description: qsTr("Change the size of forces, line loads, moments and deformations in the viewports and of the arrows in the results at the mouse. The values stay the same.")
        picture: "load_scale"
    }
    readonly property ProgramAction fitScales: FileAction {
        name: "fitscales"
        text: qsTr("fit all scales")
        picture: "zoom_all"
        onTriggered: actions.file.fitScales()
    }
    readonly property ProgramAction zoomIn: FileAction {
        name: "zoomin"
        text: qsTr("zoom in")
        picture: "zoom_in"
        standardKeys: StandardKey.ZoomIn
        onTriggered: actions.file.zoom(1.4)
    }
    readonly property ProgramAction zoomOut: FileAction {
        name: "zoomout"
        text: qsTr("zoom out")
        picture: "zoom_out"
        standardKeys: StandardKey.ZoomOut
        onTriggered: actions.file.zoom(1 / 1.4)
    }
    readonly property ProgramAction snap: FileAction {
        name: "snap"
        text: qsTr("snap")
        description: qsTr("The mouse snaps to objects, to the grid and to orthogonal directions. Click on the arrow to choose to what, and from how far away.")
        picture: "magnet"
        standardKeys: qsTr("Ctrl+U", "action | snap on-off")
        checkable: true
        checked: actions.colinProgram.isSnapping
        onTriggered: actions.colinProgram.isSnapping = checked
    }
    readonly property ProgramAction viewports: FileAction {
        name: "view"
        text: qsTr("viewports")
        description: qsTr("Choose the visible viewports. Each one can show different loads and results.")
        picture: "windows"
    }
    readonly property ProgramAction allViewports: FileAction {
        name: "allviews"
        text: qsTr("show all viewports")
        picture: "zoom_all"
        onTriggered: actions.file.showAllViews()
    }

    // calculation
    readonly property ProgramAction calculate: FileAction {
        name: "calculate"
        text: qsTr("calculate")
        description: qsTr("Calculate the support reactions, the internal forces and the displacements. The side bar shows all steps of the calculation. "
                        + "Second-order theory, below the arrow, is a single step with the normal forces of first-order theory and without imperfections.")
        picture: "calc"
        standardKeys: qsTr("Ctrl+R", "action | calculate")
        onTriggered: actions.file.calculate()
    }
    readonly property ProgramAction calculateAlways: FileAction {
        name: "autocalculate"
        text: qsTr("calculate after every change")
        description: qsTr("Keep the results up to date while you change the structure. Each file has its own setting.")
        picture: "autocalc"
        checkable: true
        checked: actions.file.isAutomatic
        onTriggered: actions.file.isAutomatic = checked
    }
    readonly property ProgramAction firstOrder: Theory {
        name: "firstorder"
        text: qsTr("first-order theory")
        picture: "first_order"
        checked: !actions.file.isSecondOrder
        onTriggered: actions.file.isSecondOrder = false
    }
    readonly property ProgramAction secondOrder: Theory {
        name: "secondorder"
        text: qsTr("second-order theory")
        picture: "second_order"
        checked: actions.file.isSecondOrder
        onTriggered: actions.file.isSecondOrder = true
    }
    readonly property ProgramAction library: ProgramAction {
        name: "library"
        text: qsTr("library")
        picture: "prof"
        standardKeys: qsTr("Ctrl+Space", "action | library")
        onTriggered: actions.colinProgram.showPage("library", text)
    }
    readonly property ProgramAction copyResults: FileAction {
        name: "copyresults"
        text: qsTr("copy results")
        onTriggered: actions.file.copyResults()
    }
}
