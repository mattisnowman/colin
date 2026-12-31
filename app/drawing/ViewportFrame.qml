// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import Common
import Colin

// A viewport with its controls in the corners
Item {
    id: viewport

    required property ColinFile file
    required property StructureView view
    required property ContextMenus menus
    readonly property int number: view.number
    readonly property bool isAlone: file.visibleViews.length === 1
    readonly property bool isTopLeft: file.visibleViews[0] === number
    readonly property int edge: 10

    Connections { target: viewport.view; function onMenuWanted(place, at) { viewport.menus.open(place, viewport.mapToItem(null, at)) } }

    DrawingBackground { anchors.fill: parent; grid: viewport.view.grid }
    Drawing { id: drawing; anchors.fill: parent; view: viewport.view }
    MouseMarks { anchors.fill: parent; marks: viewport.view.marks; ink: ViewSettings.ink }
    Row {
        id: buttons
        anchors { top: parent.top; right: parent.right; margins: viewport.edge }
        spacing: 4
        PictureButton { visible: !viewport.isAlone; picture: "link"; checked: ViewSettings.linked[viewport.number]; isGray: !checked; onClicked: ViewSettings.toggleLink(viewport.number) }
        PictureButton { visible: !viewport.isAlone; picture: "window"; onClicked: viewport.file.visibleViews = [viewport.number] }
        PictureButton { visible: !viewport.isAlone; picture: "close"; onClicked: viewport.file.visibleViews = viewport.file.visibleViews.filter(v => v !== viewport.number) }
        PictureButton { visible: viewport.isAlone; picture: "windows"; onClicked: viewport.file.showAllViews() }
    }
    Column { // below the scale of the grid
        id: selectors
        x: viewport.edge - 4
        y: 24
        spacing: 6
        Combinations {
            visible: viewport.isTopLeft && combinations.length > 0
            combinations: viewport.file.combinations
            onToggled: i => viewport.file.toggleCombination(i)
        }
        ShownResults { id: results; number: viewport.number }
    }

    // hints, until it was found once
    component Hint: Text { color: ViewSettings.ink }
    Hint {
        visible: viewport.isTopLeft && viewport.file.isEmpty
        anchors { top: buttons.bottom; right: parent.right; rightMargin: viewport.edge; topMargin: viewport.edge }
        horizontalAlignment: Text.AlignRight
        text: qsTr("Draw a beam to start,\nthen add supports and loads.")
    }
    Hint {
        visible: viewport.isTopLeft && !viewport.file.isEmpty && !ViewSettings.foundResults
        x: selectors.x + results.width + viewport.edge
        y: selectors.y + results.y + (results.height - height) / 2
        text: qsTr("← choose visible results")
    }
    Hint {
        visible: viewport.isAlone && !viewport.file.isEmpty && !ViewSettings.foundViews
        anchors { right: buttons.left; rightMargin: viewport.edge; verticalCenter: buttons.verticalCenter }
        text: qsTr("split the view →")
    }

    ThermometerBox { view: viewport.view }
    ObjectTip {
        visible: viewport.visible && viewport.view.hasMouse && !viewport.view.asksTemperature && !viewport.menus.isOpen
        below: drawing
        mouse: viewport.view.mouse
        found: viewport.view.tip
        ResultsPicture { view: viewport.view; visible: width > 0 }
    }
}
