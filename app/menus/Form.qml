// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import Common
import Colin

// The values in a FormMenu, one line for each
Column {
    readonly property var lines: Array.from(children).filter(c => c instanceof Line)
    readonly property real nameWidth: Math.max(0, ...lines.map(l => l.ownWidth)) // the same for all

    function start() { lines.find(l => l instanceof Number && l.enabled)?.forceActiveFocus() }

    component Line: FocusScope {
        id: line

        property string name
        readonly property real ownWidth: metrics.advanceWidth(name)
        default property alias content: cells.data

        implicitWidth: cells.implicitWidth + 12
        implicitHeight: cells.implicitHeight + 4
        FontMetrics { id: metrics }
        Row {
            id: cells
            x: 6
            spacing: 8
            anchors.verticalCenter: parent.verticalCenter
            Label { anchors.verticalCenter: parent.verticalCenter; width: (line.parent as Form)?.nameWidth ?? 0; text: line.name }
        }
    }

    component Number: Line { // NaN is none, the field shows the hint then
        id: number

        property real value
        property unit unit
        property string hint
        property bool isOptional: false // the field can be cleared. It is disabled without a value otherwise
        readonly property string shown: isNaN(value) ? "" : unit.shortText(value)
        signal edited(real value)

        enabled: isOptional || !isNaN(value)
        activeFocusOnTab: true
        TextField {
            width: fieldMetrics.advanceWidth("-0000000000") + 12
            padding: 3
            focus: true
            horizontalAlignment: Text.AlignRight
            text: number.shown
            placeholderText: number.hint
            selectByMouse: true
            onActiveFocusChanged: if (activeFocus) selectAll()
            onEditingFinished: {
                const entered = number.unit.toValue(text) // NaN if it is wrong
                if (text !== number.shown && (!isNaN(entered) || number.isOptional && !text.trim()))
                    number.edited(entered)
                text = Qt.binding(() => number.shown) // the old one after a wrong input
            }
            FontMetrics { id: fieldMetrics }
        }
        Label { anchors.verticalCenter: parent.verticalCenter; text: number.unit.name }
    }

    component Choice: Line {
        id: choice

        required property var choices
        required property int current
        signal chosen(int choice)

        ComboBox {
            height: 28
            model: choice.choices
            currentIndex: choice.current
            onActivated: i => { if (i !== choice.current) choice.chosen(i) }
        }
    }

    component Button: PictureButton {
        flat: true
        pictureSize: 20
    }
}
