// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

// The materials or the cross sections. It works like the tree: a click edits a cell
Item {
    id: view

    required property LibraryPart library
    required property bool isRemovable
    readonly property int count: library.rows.length - 1 // without the new one

    height: list.height

    PageList {
        id: list
        width: parent.width - 30
        rows: view.library.rows
        titles: view.library.columns
        onClicked: (row, column) => {
            if (column >= 0)
                editor.open(row, column)
            else if (row === view.count)
                standard.popup(list, 0, rowY(row) + rowHeight)
        }
        onMenuWanted: menu.popup()
    }
    Repeater { // buttons to delete
        model: view.isRemovable ? view.count : 0
        Item {
            id: button
            required property int index
            x: list.width
            y: list.rowY(index)
            width: 30
            height: list.rowHeight
            Icon { anchors.centerIn: parent; width: 20; name: "close_on" }
            TapHandler {
                onTapped: {
                    editor.write()
                    view.library.remove(button.index)
                }
            }
        }
    }

    TextField {
        id: editor
        property int row
        property int column
        function open(r, c) {
            write()
            row = r
            column = c
            text = r === view.count ? "" : c ? view.library.rows[r].values[c - 1] : view.library.rows[r].name
            visible = true
            forceActiveFocus()
            selectAll()
        }
        function write() {
            if (!visible)
                return
            visible = false
            view.library.write(row, column, text)
        }
        function next(step) {
            const columns = view.library.columns.length + 1, cell = row * columns + column + step
            write()
            if (cell >= 0 && cell < columns * (view.count + 1))
                open(Math.floor(cell / columns), cell % columns)
        }

        visible: false
        padding: 2
        selectByMouse: true
        x: list.firstWidth + column * list.otherWidth
        y: list.rowY(row)
        width: list.otherWidth
        height: list.rowHeight
        onAccepted: write()
        onActiveFocusChanged: if (!activeFocus) write()
        Keys.onShortcutOverride: event => event.accepted = event.key === Qt.Key_Escape // closes only the cell
        Keys.onEscapePressed: visible = false
        Keys.onTabPressed: next(1)
        Keys.onBacktabPressed: next(-1)
    }

    Menu {
        id: menu
        MenuItem { text: qsTr("use for new beams"); enabled: list.selected < view.count; onTriggered: view.library.use(list.selected) }
        MenuItem { text: qsTr("delete"); enabled: view.isRemovable && list.selected < view.count; onTriggered: view.library.remove(list.selected) }
    }
    Menu { // what can be added with the plus
        id: standard
        Instantiator {
            model: view.library.standard
            delegate: QtObject {
                id: series
                required property var modelData
                required property int index
                readonly property Menu sizes: Menu {
                    title: series.modelData.name
                    Repeater {
                        model: series.modelData.sizes
                        MenuItem { required property string modelData; required property int index; text: modelData; onTriggered: view.library.addStandard(series.index, index) }
                    }
                }
                readonly property MenuItem single: MenuItem { text: series.modelData.name; onTriggered: view.library.addStandard(series.index, 0) }
            }
            onObjectAdded: (i, series) => series.modelData.sizes.length ? standard.addMenu(series.sizes) : standard.addItem(series.single)
        }
    }
}
