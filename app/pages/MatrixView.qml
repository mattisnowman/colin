// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Colin

// A matrix of the calculation. The mouse shows where its elements are in the structure
Item {
    id: view

    required property CalculationSteps steps
    required property CalculationPart modelData
    signal pointed(Item matrix, point mouse)
    readonly property point atMouse: modelData.atMouse
    readonly property font font: steps.font
    readonly property color ink: palette.text
    readonly property color highlight: palette.highlight
    readonly property int maxHeight: 420
    readonly property int bar: 12
    readonly property size cell: matrix.cell
    onCellChanged: area.forceLayout()
    readonly property size cells: Qt.size(area.columns * cell.width, area.rows * cell.height)
    readonly property int fullHeight: matrix.names.height + cells.height
    readonly property int fullWidth: matrix.names.width + cells.width + (fullHeight > maxHeight ? bar : 0)
    readonly property int room: width - (factor.text ? factor.implicitWidth + 6 : 0)

    visible: modelData.isVisible
    implicitHeight: Math.min(maxHeight, fullHeight + (fullWidth > room ? bar : 0))

    // the ones at the mouse have the color of their arrow in the structure
    component Name: Rectangle {
        required property string display
        required property var lineColor
        required property bool isAtMouse
        color: isAtMouse ? Qt.alpha(view.highlight, 0.24) : "transparent"
        Text {
            anchors.centerIn: parent
            text: parent.display
            textFormat: Text.RichText
            font: view.font
            color: parent.isAtMouse && parent.lineColor ? parent.lineColor : Qt.alpha(view.ink, 0.6)
        }
    }
    component Tint: Rectangle { anchors { fill: parent; leftMargin: matrix.hasVectors ? 9 : 0; rightMargin: matrix.hasVectors ? 9 : 0 } }
    component Element: Item {
        id: element
        required property string display
        required property bool isLocked
        required property bool isMarked
        required property int row
        required property int column
        readonly property bool isAtMouse: view.atMouse.x === column && view.atMouse.y === row
        readonly property color color: display === "0" ? Qt.alpha(view.ink, 0.35) : view.ink
        Tint { visible: element.isLocked; color: Qt.alpha(view.ink, 0.09) }
        Tint { visible: element.isMarked || element.isAtMouse; color: Qt.alpha(view.highlight, element.isAtMouse ? 0.4 : 0.24) }
    }
    Component {
        id: number
        Element { id: cell; Text { anchors.centerIn: parent; text: cell.display; font: view.font; color: cell.color } }
    }
    Component {
        id: formula
        Element { id: cell; Fraction { anchors.centerIn: parent; text: cell.display; font: view.font; color: cell.color } }
    }

    MatrixModel { id: matrix; part: view.modelData }
    HorizontalHeaderView {
        anchors { left: area.left; right: area.right }
        syncView: area
        delegate: Name { required property int column; isAtMouse: view.atMouse.x === column; implicitHeight: matrix.names.height }
    }
    VerticalHeaderView {
        anchors { top: area.top; bottom: area.bottom }
        syncView: area
        delegate: Name { required property int row; isAtMouse: view.atMouse.y === row; implicitWidth: matrix.names.width }
    }
    TableView {
        id: area
        x: matrix.names.width
        y: matrix.names.height
        width: Math.min(view.room, view.fullWidth) - x
        height: view.height - y
        contentWidth: view.cells.width + (view.fullHeight > view.maxHeight ? view.bar : 0)
        contentHeight: view.cells.height + (view.fullWidth > view.room ? view.bar : 0)
        model: matrix
        columnWidthProvider: () => view.cell.width
        rowHeightProvider: () => view.cell.height
        delegate: matrix.hasFractions ? formula : number
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.AutoFlickIfNeeded
        ScrollBar.vertical: ScrollBar {}
        ScrollBar.horizontal: ScrollBar {}

        // the brackets belong to the elements, a part of a matrix is not closed
        Repeater {
            model: matrix.hasVectors ? area.columns : 1
            delegate: Brackets {
                required property int index
                readonly property int margin: matrix.hasVectors ? 9 : 1
                x: index * view.cell.width + margin
                y: 1
                width: (matrix.hasVectors ? view.cell.width : view.cells.width) - 2 * margin
                height: view.cells.height - 2
            }
        }
        Text { visible: matrix.isEquation; x: view.cell.width - width / 2; y: (view.cells.height - height) / 2; text: "="; font: view.font; color: view.ink }
        MouseArea {
            z: 2 // above the elements
            width: view.cells.width
            height: view.cells.height
            hoverEnabled: true
            function point(mouse) {
                view.pointed(area, mapToItem(area, mouse.x, mouse.y))
                const cell = Qt.point(Math.floor(mouse.x / view.cell.width), Math.floor(mouse.y / view.cell.height))
                view.steps.pointAt(view.modelData, cell)
                return cell
            }
            onPositionChanged: mouse => point(mouse)
            onExited: view.steps.pointAt(view.modelData, Qt.point(-1, -1))
            onClicked: mouse => view.steps.pick(view.modelData, point(mouse)) // a finger does not enter before
        }
    }
    Text {
        id: factor
        anchors { left: area.right; leftMargin: 6; verticalCenter: area.verticalCenter }
        text: matrix.factor
        font: view.font
        color: view.ink
    }
    Connections {
        target: view.modelData
        function onScrollWanted(cell, toCenter) { area.positionViewAtCell(cell, toCenter ? TableView.AlignCenter : TableView.Contain) }
    }
}
