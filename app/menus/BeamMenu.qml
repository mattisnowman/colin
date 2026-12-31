// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

ObjectMenu {
    id: menu

    object: BeamObject { id: beam; file: menu.file }

    FormMenu.Title { text: qsTr("beam #%1").arg(beam.number); picture: ViewSettings.toolIcon(Draw.DrawBeam) }
    Form {
        Form.Choice { name: qsTr("cross section"); choices: beam.crossSections; current: beam.crossSection; onChosen: i => beam.crossSection = i }
        Form.Choice { name: qsTr("material"); choices: beam.materials; current: beam.material; onChosen: i => beam.material = i }
        Hinges { name: qsTr("hinges left"); first: 0 }
        Hinges { name: qsTr("hinges right"); first: 3 }
    }
    FormMenu {
        title: qsTr("springs")
        Form {
            Repeater {
                model: [qsTr("u left"), qsTr("w left"), qsTr("φ left"), qsTr("u right"), qsTr("w right"), qsTr("φ right")]
                Form.Number {
                    required property string modelData
                    required property int index
                    name: modelData
                    value: beam.springs[index].value
                    unit: beam.springs[index].unit
                    hint: beam.hinges[index] ? qsTr("free") : qsTr("locked")
                    isOptional: true
                    onEdited: c => beam.setSpring(index, c)
                }
            }
        }
    }
    MenuSeparator {}
    PictureItem { text: qsTr("copy"); picture: "copy"; onTriggered: beam.copy() }
    PictureItem { text: qsTr("cut"); picture: "cut"; onTriggered: beam.cut() }
    MenuSeparator {}
    PictureItem { text: qsTr("delete"); onTriggered: beam.remove() }

    component Hinges: Form.Line {
        id: row
        required property int first
        Row {
            Repeater {
                model: [Draw.DrawJointN, Draw.DrawJointQ, Draw.DrawJointM]
                Form.Button {
                    required property int modelData
                    required property int index
                    picture: ViewSettings.toolIcon(modelData)
                    checked: beam.hinges[row.first + index]
                    onClicked: beam.toggleHinge(row.first + index)
                }
            }
        }
    }
}
