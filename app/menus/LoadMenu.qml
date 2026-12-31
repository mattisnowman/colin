// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQml.Models
import QtQuick
import QtQuick.Controls
import Common
import Colin

// Also for temperatures and displacements
ObjectMenu {
    id: menu

    object: LoadObject { id: load; file: menu.file }

    FormMenu.Title { text: load.title; picture: load.icon }
    Form {
        Repeater {
            model: load.values.length // the fields stay when a value changes
            Form.Number {
                required property int index
                readonly property var entry: load.values[index]
                name: entry.name
                value: entry.value
                unit: entry.unit
                onEdited: v => load.setValue(entry.component, v)
            }
        }
        Form.Line {
            name: load.isDouble ? qsTr("end of beam") : load.isTemperature ? qsTr("type") : load.isDistributed ? qsTr("form") : ""
            visible: name
            Row {
                Repeater {
                    model: load.types
                    Form.Button {
                        required property var modelData
                        picture: modelData.icon
                        checked: load.type === modelData.type
                        onClicked: load.type = modelData.type
                    }
                }
            }
        }
    }
    FormMenu {
        id: sets
        title: qsTr("load set")
        picture: "bls"
        PictureItem { text: qsTr("none"); checkable: true; autoExclusive: true; checked: load.loadSet < 0; onTriggered: load.moveTo(-1) }
        Instantiator { // a Repeater gets the order wrong
            model: load.loadSets
            onObjectAdded: (i, item) => sets.insertItem(i + 1, item)
            onObjectRemoved: (i, item) => sets.removeItem(item)
            PictureItem {
                required property var modelData
                text: modelData.name.replace(/&/g, "&&")
                picture: modelData.icon
                checkable: true
                autoExclusive: true
                checked: load.loadSet === modelData.number
                onTriggered: load.moveTo(modelData.number)
            }
        }
        MenuSeparator {}
        PictureItem { text: qsTr("new load set"); onTriggered: load.moveToNew() }
    }
    MenuSeparator {}
    PictureItem { text: qsTr("copy"); picture: "copy"; onTriggered: load.copy() }
    PictureItem { text: qsTr("cut"); picture: "cut"; onTriggered: load.cut() }
    MenuSeparator {}
    PictureItem { text: qsTr("delete"); onTriggered: load.remove() }
}
