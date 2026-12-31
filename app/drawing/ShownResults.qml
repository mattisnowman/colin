// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

// The visible results of a viewport. Under the mouse all of them and the visible parts of the structure
HoverBox {
    id: box

    required property int number // of the viewport
    readonly property int elements: ViewSettings.elements[number]
    readonly property string explanation: [...results.children, ...parts.children].find(b => b.hovered)?.modelData.explanation ?? ""

    MouseTip {
        visible: box.isOpen && box.explanation
        below: box
        mouse: box.mouse
        Label { text: box.explanation; textFormat: Text.RichText }
    }

    component ElementButton: PictureButton {
        required property var modelData
        checked: box.elements & modelData.element
        isGray: !checked
        onClicked: ViewSettings.toggle(box.number, modelData.element)
    }
    Column {
        spacing: box.gap
        Row {
            id: results
            spacing: box.gap
            Repeater {
                model: ViewSettings.results
                ElementButton {
                    id: letter
                    visible: box.isOpen || checked
                    width: 26
                    height: 26
                    contentItem: Label {
                        enabled: !letter.isGray
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        text: letter.modelData.name
                        font { family: ViewSettings.letterFont.family; pointSize: ViewSettings.letterFont.pointSize; italic: true }
                    }
                    Rectangle { // the color of the diagram
                        visible: letter.checked
                        anchors { bottom: parent.bottom; left: parent.left; right: parent.right; margins: 3 }
                        height: 2
                        color: ViewSettings.colors[letter.modelData.name]
                    }
                }
            }
            PictureButton { visible: !box.isOpen && !ViewSettings.results.some(r => box.elements & r.element); picture: "close"; isGray: true } // something has to be there for the mouse
        }
        Row {
            id: parts
            visible: box.isOpen
            spacing: box.gap
            Repeater {
                model: ViewSettings.parts
                ElementButton { picture: modelData.icon }
            }
        }
    }
}
