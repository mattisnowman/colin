// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import Common
import Colin

// The visible viewports: a click or a frame around several ones chooses them
DropDown {
    id: views

    required property ColinActions actions
    readonly property ColinFile file: actions.file

    Item {
        implicitWidth: 250
        implicitHeight: 250

        Repeater {
            id: fields
            model: 4
            Rectangle {
                id: field
                required property int index
                readonly property bool isShown: views.file.visibleViews.includes(index)
                readonly property bool isChosen: area.pressed && area.touches(field)
                x: 7 + index % 2 * 125
                y: 7 + Math.floor(index / 2) * 125
                width: 111
                height: 111
                border { width: isChosen ? 3 : 1; color: isChosen || isShown ? palette.highlight : palette.windowText }
                color: isShown ? Qt.alpha(palette.highlight, 0.2) : palette.base
                Row {
                    anchors.centerIn: parent
                    spacing: 8
                    Repeater {
                        model: ViewSettings.results.filter(r => ViewSettings.elements[field.index] & r.element)
                        Text { required property var modelData; text: modelData.name; color: ViewSettings.colors[modelData.name]; font.pointSize: 18 }
                    }
                }
            }
        }
        Rectangle { // the frame that is dragged
            visible: area.pressed
            x: Math.min(area.start.x, area.mouseX)
            y: Math.min(area.start.y, area.mouseY)
            width: Math.abs(area.start.x - area.mouseX)
            height: Math.abs(area.start.y - area.mouseY)
            color: Qt.alpha(views.palette.highlight, 0.2)
            border.color: views.palette.highlight
        }
        MouseArea {
            id: area
            property point start
            anchors.fill: parent
            function touches(field) {
                return Math.max(start.x, mouseX) >= field.x && Math.min(start.x, mouseX) <= field.x + field.width
                    && Math.max(start.y, mouseY) >= field.y && Math.min(start.y, mouseY) <= field.y + field.height
            }
            onPressed: start = Qt.point(mouseX, mouseY)
            onReleased: {
                const chosen = [0, 1, 2, 3].filter(i => touches(fields.itemAt(i)))
                if (chosen.length)
                    views.file.visibleViews = chosen
                views.close()
            }
        }
    }
    ActionButton { action: views.actions.allViewports; panel: views }
    ActionButton { action: views.actions.fullScreen; panel: views }
}
