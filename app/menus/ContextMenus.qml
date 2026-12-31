// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Common
import Colin

// The menus of the right mouse button in the viewports and in the tree, for the visible file
Item {
    id: menus

    required property ColinActions actions
    readonly property ColinFile file: actions.file
    readonly property bool isOpen: [nodeMenu, beamMenu, loadMenu, emptyMenu].some(m => m.visible) // over a viewport

    function open(place, position) { // in the window
        const at = mapFromItem(null, position)
        const isPart = place.part >= 0
        switch (place.list) {
        case StructureModel.LoadSets:
            return place.object < 0 ? newLoadSetMenu.popup(menus, at) : loadSetMenu.show(place.object, at)
        case StructureModel.Combinations:
            combinedSetMenu.part = place.part
            return place.object < 0 ? newCombinationMenu.popup(menus, at) : (isPart ? combinedSetMenu : combinationMenu).show(place.object, at)
        case StructureModel.Nothing:
            return emptyMenu.popup(menus, at)
        }
        if (place.object >= 0 && !isPart)
            ({[StructureModel.Nodes]: nodeMenu, [StructureModel.Beams]: beamMenu}[place.list] ?? loadMenu).show(place.object, at)
    }
    function askColor(loadSet) {
        colored.number = loadSet
        colorDialog.selectedColor = colored.color
        colorDialog.open()
    }

    NodeMenu { id: nodeMenu; file: menus.file }
    BeamMenu { id: beamMenu; file: menus.file }
    LoadMenu { id: loadMenu; file: menus.file }
    LoadSetMenu { id: loadSetMenu; file: menus.file; onColorWanted: menus.askColor(object.number) }
    CombinationMenu { id: combinationMenu; file: menus.file }
    CombinedSetMenu { id: combinedSetMenu; file: menus.file }
    Menu {
        id: newLoadSetMenu
        PictureItem { text: qsTr("new load set"); onTriggered: menus.file.addLoadSet() }
    }
    Menu {
        id: newCombinationMenu
        PictureItem { text: qsTr("new combination"); onTriggered: menus.file.addCombination() }
    }
    Menu {
        id: emptyMenu
        width: 220
        ActionItem { action: menus.actions.paste }
        ActionItem { action: menus.actions.selectAll }
        MenuSeparator {}
        ActionItem { action: menus.actions.zoomAll }
        ActionItem { action: menus.actions.calculate }
    }

    LoadSetObject { id: colored; file: menus.file }
    ColorDialog {
        id: colorDialog
        title: colored.name
        onAccepted: colored.color = selectedColor
    }
}
