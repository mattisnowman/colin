// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common

// A list on a page, looks like the tree. The page scrolls instead of the list
Column {
    id: list

    required property var rows // maps with name, icon and values, can have isBold and isHint
    property list<string> titles // of the values
    property Component value: Cell { required property string modelData; text: modelData }
    property int selected: -1
    readonly property int firstWidth: 40
    readonly property int otherWidth: (width - firstWidth) / (titles.length + 1)
    readonly property int rowHeight: 30
    function rowY(row) { return 24 + row * rowHeight }
    signal clicked(int row, int column) // the icon is column -1, the name 0
    signal menuWanted(int row)

    component Cell: Text {
        width: list.otherWidth
        height: list.rowHeight
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        color: palette.text
    }

    Row {
        Item { width: list.firstWidth; height: 24 }
        Repeater {
            model: [qsTr("name"), ...list.titles]
            Label { required property string modelData; width: list.otherWidth; height: 24; verticalAlignment: Text.AlignVCenter; text: modelData }
        }
    }
    Repeater {
        model: list.rows.length
        Rectangle {
            id: row
            required property int index
            readonly property var entry: list.rows[index]
            readonly property bool isSelected: list.selected === index
            width: list.width
            height: list.rowHeight
            color: isSelected ? list.palette.highlight : index % 2 ? list.palette.alternateBase : list.palette.base
            palette.text: isSelected ? list.palette.highlightedText : list.palette.text // of all its cells
            Row {
                Item {
                    width: list.firstWidth
                    height: list.rowHeight
                    Icon { x: 8; anchors.verticalCenter: parent.verticalCenter; name: row.entry.icon }
                }
                Cell {
                    text: row.entry.name
                    font.bold: row.entry.isBold ?? false
                    color: row.entry.isHint && !row.isSelected ? list.palette.disabled.text : palette.text
                }
                Repeater { model: row.entry.values; delegate: list.value }
            }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onClicked: mouse => {
                    list.selected = row.index
                    if (mouse.button === Qt.RightButton)
                        list.menuWanted(row.index)
                    else
                        list.clicked(row.index, Math.floor((mouse.x - list.firstWidth) / list.otherWidth))
                }
            }
        }
    }
}
