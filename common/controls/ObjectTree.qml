// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common

// The tree with everything that is drawn: how it looks and how it is used
ListView {
    id: tree

    readonly property point noCell: Qt.point(-2, -2) // rows that are just removed have -1
    property point editing: noCell // the open cell
    property point lastEdited: noCell
    readonly property int rowHeight: 24
    readonly property int otherWidth: Math.max(model.titleWidth, (width - bar.width - model.firstWidth) / 5)
    signal menuWanted(int row, point position)

    function edit(cell) {
        OpenFields.write()
        if (cell.y < 0 || cell.y >= count || !model.isEditable(cell))
            return
        currentIndex = cell.y
        positionViewAtIndex(cell.y, ListView.Contain)
        const left = cell.x ? model.firstWidth + (cell.x - 1) * otherWidth : 0
        const right = model.firstWidth + cell.x * otherWidth + bar.width
        contentX = Math.max(0, Math.min(left, Math.max(contentX, right - width)))
        editing = cell
        lastEdited = cell
    }
    // returns where the cell is now
    function write(text) {
        const cell = Qt.point(editing.x, editing.y) // a copy, editing would be a reference
        if (cell.y < 0)
            return cell
        editing = noCell
        return model.enter(cell, text)
    }
    function editSelection() {
        forceActiveFocus() // an open editor writes its value
        edit(model.firstOfSelection())
    }
    function keyInCell(event, text) {
        const isTab = event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab
        const step = event.key === Qt.Key_Down ? 1 : event.key === Qt.Key_Up ? -1 : 0
        if (event.key === Qt.Key_Escape)
            editing = noCell
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            write(text)
        else if (isTab || step) {
            const cell = write(text)
            forceActiveFocus()
            edit(isTab ? model.next(cell, event.key === Qt.Key_Tab) : Qt.point(cell.x, cell.y + step))
            event.accepted = true
            return
        } else
            return
        forceActiveFocus()
        event.accepted = true
    }

    clip: true
    activeFocusOnTab: true
    keyNavigationEnabled: false
    boundsBehavior: Flickable.StopAtBounds
    flickableDirection: Flickable.HorizontalAndVerticalFlick
    contentWidth: Math.max(width, model.firstWidth + 5 * otherWidth + bar.width)
    ScrollBar.vertical: ScrollBar { id: bar }
    ScrollBar.horizontal: ScrollBar {}

    Keys.onPressed: event => {
        // the keys start at the selected row, it can be selected in the drawing
        const selected = model.firstSelected()
        const i = selected >= 0 ? selected : currentIndex
        const step = {[Qt.Key_Down]: 1, [Qt.Key_Up]: -1, [Qt.Key_PageDown]: 20, [Qt.Key_PageUp]: -20}[event.key]
        if (step) {
            currentIndex = Math.max(0, Math.min(count - 1, i + step))
            model.select(currentIndex, event.modifiers & Qt.ShiftModifier)
            positionViewAtIndex(currentIndex, ListView.Contain)
        } else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) {
            const isForward = event.key === Qt.Key_Tab
            edit(model.next(Qt.point(lastEdited.y === i ? lastEdited.x : isForward ? 0 : 5, i), isForward))
        }
        else if ((event.key === Qt.Key_Right || event.key === Qt.Key_Left) && i >= 0
                 && model.isOpen(i) !== (event.key === Qt.Key_Right))
            model.toggle(i)
        else
            return
        event.accepted = true
    }

    delegate: Rectangle {
        id: row

        required property int index
        required property var cells
        required property int depth
        required property bool hasParts
        required property bool isOpen
        required property bool isSelected

        width: tree.contentWidth
        height: tree.rowHeight
        color: isSelected ? tree.model.selectedRow : index % 2 ? tree.palette.alternateBase : tree.palette.base

        function columnAt(x) { return x < tree.model.firstWidth ? 0 : 1 + Math.floor((x - tree.model.firstWidth) / tree.otherWidth) }

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.LeftButton | Qt.RightButton
            onPressed: mouse => {
                tree.forceActiveFocus()
                tree.currentIndex = row.index
                if (arrow.contains(mapToItem(arrow, mouse.x, mouse.y)))
                    return
                if (mouse.button === Qt.LeftButton || !row.isSelected)
                    tree.model.select(row.index, mouse.modifiers)
            }
            onClicked: mouse => {
                const column = row.columnAt(mouse.x)
                if (mouse.button === Qt.RightButton)
                    tree.menuWanted(row.index, mapToItem(null, mouse.x, mouse.y))
                else if (row.hasParts && arrow.contains(mapToItem(arrow, mouse.x, mouse.y)))
                    tree.model.toggle(row.index)
                else if (mouse.modifiers === Qt.NoModifier) // they select several rows
                    tree.cellClicked(row.index, column)
            }
            onPressAndHold: mouse => tree.menuWanted(row.index, mapToItem(null, mouse.x, mouse.y))
            onDoubleClicked: if (row.hasParts) tree.model.toggle(row.index)
        }
        Item {
            id: arrow
            x: row.depth * 20
            width: 20
            height: parent.height
            visible: row.hasParts
            Text { anchors.centerIn: parent; text: row.isOpen ? "▾" : "▸"; color: tree.palette.text }
        }
        Repeater {
            model: 6 // they stay when a value changes, the open one keeps the focus
            Item {
                id: cell
                required property int index
                readonly property var modelData: row.cells[index]
                readonly property bool isEdited: tree.editing.y === row.index && tree.editing.x === index
                readonly property int indent: index ? 3 : row.depth * 20 + 20

                x: index ? tree.model.firstWidth + (index - 1) * tree.otherWidth : 0
                width: index ? tree.otherWidth : tree.model.firstWidth
                height: row.height
                clip: true

                Icon { x: cell.indent; name: cell.modelData.icon }
                Loader { // only few cells have one
                    active: cell.modelData.hasCheck
                    anchors.fill: parent
                    sourceComponent: CheckBox { checked: cell.modelData.checked; onToggled: tree.model.check(row.index, checked) }
                }
                Text {
                    x: cell.indent + (cell.modelData.icon ? 28 : 0)
                    width: parent.width - x - 2
                    height: parent.height
                    verticalAlignment: Text.AlignVCenter
                    elide: Text.ElideRight
                    text: cell.modelData.text
                    textFormat: Text.PlainText
                    font.bold: cell.modelData.bold
                    color: cell.modelData.isHint ? tree.palette.disabled.text : tree.palette.text
                }
                Loader {
                    active: cell.isEdited
                    focus: active // it would keep the focus of the tree
                    x: cell.index ? 0 : cell.indent + 26
                    width: parent.width - x
                    height: parent.height
                    sourceComponent: !active ? null : tree.model.choices(tree.editing).all.length ? list : field
                    onLoaded: {
                        item.forceActiveFocus(Qt.TabFocusReason) // the text of a combo box needs a reason
                        if (item.editable)
                            item.contentItem.selectAll()
                    }
                }
            }
        }
    }
    signal clicked(int row, int column)
    function cellClicked(row, column) {
        edit(Qt.point(column, row))
        clicked(row, column)
    }

    Component {
        id: field
        TextField {
            id: edit
            padding: 2
            text: tree.model.text(tree.editing)
            selectByMouse: true
            Component.onCompleted: selectAll()
            Keys.priority: Keys.BeforeItem
            Keys.onShortcutOverride: event => event.accepted = event.key === Qt.Key_Escape // closes only the cell
            Keys.onPressed: event => tree.keyInCell(event, text)
            onActiveFocusChanged: if (!activeFocus) tree.write(text)
            Connections { target: OpenFields; function onWrite() { tree.write(edit.text) } }
        }
    }
    Component {
        id: list
        ChoiceBox {
            id: box
            choices: tree.model.choices(tree.editing)
            Keys.priority: Keys.BeforeItem
            Keys.onShortcutOverride: event => event.accepted = event.key === Qt.Key_Escape // closes only the cell
            Keys.onPressed: event => { if (!popup.visible) tree.keyInCell(event, shownText()) }
            onActivated: tree.write(currentText)
            onActiveFocusChanged: if (!activeFocus && !popup.visible) tree.write(shownText())
            Connections { target: OpenFields; function onWrite() { tree.write(box.shownText()) } }
        }
    }
}
