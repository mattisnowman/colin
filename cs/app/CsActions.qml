// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import ColinCs

// What the user can do in Colin-cs
ProgramActions {
    id: actions

    readonly property CsProgram csProgram: CsProgram {}
    readonly property CsFile file: csProgram.file
    program: csProgram
    sideBar.description: qsTr("Show or hide the list of all parts and the steps of the calculation.")

    component FileAction: ProgramAction { enabled: actions.csProgram.showsFile }
    component SelectionAction: ProgramAction { enabled: actions.csProgram.showsFile && actions.file.hasSelection }
    component Tool: FileAction {
        required property int tool
        checkable: true
        ActionGroup.group: actions.tools
        onTriggered: actions.csProgram.startTool(tool)
    }
    readonly property ActionGroup tools: ActionGroup {}

    // clipboard and selection
    readonly property ProgramAction copy: SelectionAction {
        name: "copy"
        text: qsTr("copy")
        description: qsTr("Copy the selected parts to the clipboard.")
        picture: "copy"
        standardKeys: StandardKey.Copy
        onTriggered: actions.file.copy()
    }
    readonly property ProgramAction cut: SelectionAction {
        name: "cut"
        text: qsTr("cut")
        description: qsTr("Move the selected parts to the clipboard.")
        picture: "cut_profile"
        standardKeys: StandardKey.Cut
        onTriggered: actions.file.cut()
    }
    readonly property ProgramAction paste: ProgramAction {
        name: "paste"
        text: qsTr("paste")
        description: qsTr("Add the parts from the clipboard on the right side.")
        picture: "paste"
        standardKeys: StandardKey.Paste
        enabled: actions.csProgram.showsFile && actions.csProgram.canPaste
        onTriggered: {
            actions.move.trigger()
            actions.file.paste()
        }
    }
    readonly property ProgramAction deleteSelection: SelectionAction {
        name: "delete"
        text: qsTr("delete")
        standardKeys: StandardKey.Delete
        onTriggered: actions.file.deleteSelection()
    }
    readonly property ProgramAction selectAll: FileAction {
        name: "selectall"
        text: qsTr("select all")
        standardKeys: StandardKey.SelectAll
        onTriggered: actions.file.selectAll()
    }
    readonly property ProgramAction switchHoles: SelectionAction {
        name: "switchholes"
        text: qsTr("area ↔ hole")
        picture: "hole"
        standardKeys: qsTr("Ctrl+H")
        onTriggered: actions.file.switchHoles()
    }
    readonly property ProgramAction rotate: SelectionAction { // asks for the angle
        name: "rotate"
        text: qsTr("rotate")
        description: qsTr("Rotate the selected parts together about their center.")
        picture: "rotate"
        standardKeys: qsTr("Ctrl+T")
    }
    readonly property ProgramAction copyForColin: ProgramAction {
        name: "copyforcolin"
        text: qsTr("copy for Colin")
        description: qsTr("Copy A, Ix as I, and the height. Paste it in Colin to add the cross section to the library.")
        picture: "node"
        standardKeys: qsTr("Ctrl+Shift+C")
        enabled: actions.csProgram.showsFile && actions.file.isPossible
        onTriggered: actions.file.copyForColin()
    }

    // tools
    readonly property ProgramAction rectangle: Tool {
        name: "rectangle"
        text: qsTr("rectangle")
        description: qsTr("Click on two opposite corners.")
        picture: "rectangle"
        standardKeys: qsTr("Ctrl+R")
        tool: SectionView.Rectangle
    }
    readonly property ProgramAction circle: Tool {
        name: "circle"
        text: qsTr("circle")
        description: qsTr("Click on the center and on any point of the circle.")
        picture: "circle"
        standardKeys: qsTr("Ctrl+K")
        tool: SectionView.Circle
    }
    readonly property ProgramAction sector: Tool {
        name: "sector"
        text: qsTr("sector")
        description: qsTr("A slice of a circle: click on the center, then on the start and the end of the arc. It runs counterclockwise.")
        picture: "sector"
        standardKeys: qsTr("Ctrl+B")
        tool: SectionView.Sector
    }
    readonly property ProgramAction polygon: Tool {
        name: "polygon"
        text: qsTr("polygon")
        description: qsTr("Click on all corners. A click on the first one, a double click or Enter closes it. It is split into triangles.")
        picture: "polygon"
        standardKeys: qsTr("Ctrl+G")
        tool: SectionView.Polygon
    }
    readonly property ProgramAction round: Tool {
        name: "round"
        text: qsTr("round corners")
        description: qsTr("Click on a corner and then as far away from it as the radius, or press Enter to type the radius. Keep Ctrl pressed to choose several corners first. "
                        + "An inner one gets a square, or two triangles, minus a sector. From an outer one the square is subtracted and the sector is added.")
        picture: "round"
        standardKeys: qsTr("Ctrl+F")
        tool: SectionView.Round
    }
    move: Tool {
        name: "move"
        text: qsTr("move")
        description: qsTr("Drag parts, their points or the view. Keep Ctrl pressed to add a part to the selection.")
        picture: "move"
        tool: SectionView.Move
        checked: true
    }
    readonly property ProgramAction select: Tool {
        name: "select"
        text: qsTr("select")
        description: qsTr("Click on a part or drag a frame: to the right it selects what is completely inside, to the left all it touches. Keep Ctrl pressed to add to the selection.")
        picture: "select_profile"
        tool: SectionView.Select
    }
    readonly property ProgramAction drawHoles: FileAction {
        name: "drawholes"
        title: qsTr("draw holes")
        text: actions.csProgram.isHole ? qsTr("draw holes") : qsTr("draw areas")
        description: actions.csProgram.isHole ? qsTr("What you draw is subtracted. Click to draw areas again, or keep Shift pressed.")
                                       : qsTr("What you draw is added. Click to draw holes instead, or keep Shift pressed.")
        picture: actions.csProgram.isHole ? "subtract" : "add"
        standardKeys: qsTr("Ctrl+D")
        onTriggered: actions.csProgram.drawsHoles = !actions.csProgram.drawsHoles
    }
    readonly property ProgramAction snap: FileAction {
        name: "snap"
        text: qsTr("snap")
        description: qsTr("The mouse snaps to the grid, to the points of the parts and to orthogonal directions. Click on the arrow for more options.")
        picture: "magnet"
        standardKeys: qsTr("Ctrl+U")
        checkable: true
        checked: actions.csProgram.isSnapping
        onTriggered: actions.csProgram.isSnapping = checked
    }
    readonly property ProgramAction symmetricX: FileAction {
        name: "symmetric_x"
        text: qsTr("symmetric about the x axis")
        description: qsTr("Draw only the upper half, the lower one is its mirror image.")
        picture: "symmetric_x"
        checkable: true
        checked: actions.file.symmetricX
        onTriggered: actions.file.symmetricX = checked
    }
    readonly property ProgramAction symmetricY: FileAction {
        name: "symmetric_y"
        text: qsTr("symmetric about the y axis")
        description: qsTr("Draw only the right half, the left one is its mirror image.")
        picture: "symmetric_y"
        checkable: true
        checked: actions.file.symmetricY
        onTriggered: actions.file.symmetricY = checked
    }

    // view
    readonly property ProgramAction zoomAll: FileAction {
        name: "zoomall"
        text: qsTr("zoom all")
        description: qsTr("Show the entire cross section.")
        picture: "zoom_all"
        standardKeys: qsTr("Ctrl+E")
        onTriggered: actions.file.view.zoomAll()
    }
    readonly property ProgramAction zoomIn: FileAction {
        name: "zoomin"
        text: qsTr("zoom in")
        picture: "zoom_in"
        standardKeys: StandardKey.ZoomIn
        onTriggered: actions.file.view.zoomIn()
    }
    readonly property ProgramAction zoomOut: FileAction {
        name: "zoomout"
        text: qsTr("zoom out")
        picture: "zoom_out"
        standardKeys: StandardKey.ZoomOut
        onTriggered: actions.file.view.zoomOut()
    }
}
