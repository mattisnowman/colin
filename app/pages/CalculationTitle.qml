// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Colin

// The title of a step. The beam, the load and the combination in it can be chosen
Row {
    id: title

    required property CalculationSteps steps
    required property CalculationPart modelData
    readonly property font big: Object.assign(steps.scaled(steps.font, 1.4), {bold: true})

    visible: modelData.isVisible
    topPadding: 3 * steps.spacing
    spacing: 6
    Repeater {
        model: title.modelData.pieces
        delegate: DelegateChooser {
            role: "isChoice"
            DelegateChoice {
                roleValue: true
                ComboBox { // written like the text around it, with a small arrow
                    id: choice
                    required property var modelData
                    readonly property color arrow: palette.highlight
                    model: modelData.names
                    currentIndex: modelData.current
                    font: title.big
                    padding: 0
                    implicitContentWidthPolicy: ComboBox.WidestText
                    width: label.implicitWidth + 20
                    height: label.implicitHeight
                    background: null
                    contentItem: TextInput { id: label; enabled: false; text: choice.displayText; font: choice.font; color: choice.palette.text } // with a Text the list has no width
                    indicator: Text { x: choice.width - 15; anchors.verticalCenter: parent.verticalCenter; text: "▾"; font: choice.font; color: choice.arrow }
                    popup.width: implicitContentWidth + 40
                    onActivated: i => title.steps.choose(modelData.choice, i)
                    HoverHandler { cursorShape: Qt.PointingHandCursor }
                }
            }
            DelegateChoice {
                Text { required property var modelData; text: modelData.text; textFormat: Text.RichText; font: title.big; color: title.palette.text }
            }
        }
    }
}
