// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import ColinCs

// An open file: the side bar with the tree and the calculation, and the drawing
FileView {
    id: page

    required property CsFile file
    readonly property CsActions csActions: actions as CsActions

    objectTree: tree
    titles: [qsTr("cross section"), qsTr("calculation")]
    tabs: [ObjectTree {
        id: tree
        model: page.file.tree
        onMenuWanted: (row, position) => {
            pointMenu.row = row
            const menu = model.isPoint(row) ? pointMenu : partMenu
            menu.popup(page, page.mapFromItem(null, position))
        }
    }, CalculationPage {
        file: page.file
    }]
    component PartActions: Repeater {
        model: [page.csActions.editInTree, page.csActions.rotate, page.csActions.switchHoles, page.csActions.copy, page.csActions.cut, page.csActions.paste, page.csActions.deleteSelection]
        ActionItem { required property ProgramAction modelData; action: modelData }
    }
    Menu { id: partMenu; width: 220; PartActions {} }
    Menu {
        id: pointMenu
        property int row
        width: 220
        MenuItem { text: qsTr("insert a point behind"); onTriggered: page.file.tree.insertPoint(pointMenu.row) }
        MenuItem { text: qsTr("delete this point"); onTriggered: page.file.tree.deletePoint(pointMenu.row) }
        MenuSeparator {}
        PartActions {}
    }

    Item {
        id: area
        readonly property SectionView view: page.file.view
        SplitView.fillWidth: true
        SplitView.minimumWidth: 200
        Connections {
            target: area.view
            function onEditRequested() { page.csActions.editInTree.trigger() }
            function onMenuWanted(at) { partMenu.popup(area, at) }
            function onRadiusWanted(text, value, from, to, decimals) {
                radius.question = text
                radius.from = from
                radius.to = to
                radius.decimals = decimals
                radius.ask(value)
            }
        }

        DrawingBackground { anchors.fill: parent; grid: area.view.grid; isUpwards: true }
        Drawing {
            id: drawing
            anchors.fill: parent
            view: area.view
            Keys.onReturnPressed: area.view.enter()
            Keys.onEnterPressed: area.view.enter()
        }
        MouseMarks { anchors.fill: parent; marks: area.view.marks; ink: area.view.grid.ink }
        Rectangle {
            anchors { top: parent.top; right: parent.right; margins: 5 }
            width: 170
            height: results.height + 8
            radius: 4
            color: Qt.alpha(area.view.grid.background, 0.82)
            Text { id: results; x: 4; y: 4; width: parent.width - 8; text: area.view.results; textFormat: Text.RichText; wrapMode: Text.Wrap; font.pixelSize: 12; color: area.view.grid.ink }
        }
        NumberDialog { id: radius; title: qsTr("round corners"); onChosen: r => area.view.setRadius(r); onRejected: area.view.findCorners() }
        NewsPanel { warnings: page.file.warnings }
        ObjectTip {
            visible: area.visible && area.view.hasMouse && !partMenu.visible
            below: drawing
            mouse: area.view.mouse
            found: area.view.tip
        }
    }
}
