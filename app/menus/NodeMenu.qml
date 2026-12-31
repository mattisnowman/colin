// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

ObjectMenu {
    id: menu

    object: NodeObject { id: node; file: menu.file }

    FormMenu.Title { text: qsTr("node #%1").arg(node.number); picture: ViewSettings.toolIcon(Draw.DrawNode) }
    Form {
        Form.Number { name: "x"; value: node.x; unit: node.meter; onEdited: x => node.x = x }
        Form.Number { name: "z"; value: node.z; unit: node.meter; onEdited: z => node.z = z }
        Form.Line {
            name: qsTr("support")
            Row {
                Form.Button { picture: ViewSettings.toolIcon(Draw.DrawSupportH); checked: node.locked[0]; onClicked: node.toggleLock(0) }
                Form.Button { picture: ViewSettings.toolIcon(Draw.DrawSupportV); checked: node.locked[1]; onClicked: node.toggleLock(1) }
                Form.Button { picture: ViewSettings.toolIcon(Draw.DrawSupportM); checked: node.locked[2]; onClicked: node.toggleLock(2) }
            }
        }
        Form.Number { name: "α"; value: node.angle; unit: node.degree; hint: qsTr("no support"); onEdited: angle => node.angle = angle }
    }
    FormMenu {
        title: qsTr("springs")
        Form {
            Repeater {
                model: ["x", "z", "φ"]
                Form.Number {
                    required property string modelData
                    required property int index
                    name: modelData
                    value: node.springs[index].value
                    unit: node.springs[index].unit
                    hint: node.locked[index] ? qsTr("locked") : qsTr("free")
                    isOptional: true
                    onEdited: c => node.setSpring(index, c)
                }
            }
        }
    }
    MenuSeparator {}
    PictureItem { text: qsTr("copy"); picture: "copy"; onTriggered: node.copy() }
    PictureItem { text: qsTr("cut"); picture: "cut"; onTriggered: node.cut() }
    MenuSeparator {}
    PictureItem { text: qsTr("delete"); onTriggered: node.remove() }
}
