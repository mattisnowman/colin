// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import Colin

// All steps of the calculation with their numbers
PaperPage {
    id: page

    required property CalculationSteps steps
    readonly property int indent: 16
    property Item pointedAt // the matrix at the mouse
    property point mouse    // there

    contentHeight: column.height + 20

    Column {
        id: column
        x: 20
        width: page.width - 40
        spacing: page.steps.spacing
        Repeater {
            model: page.steps.parts
            delegate: DelegateChooser {
                role: "kind"
                DelegateChoice { roleValue: "title"; CalculationTitle { steps: page.steps } }
                DelegateChoice {
                    roleValue: "matrix"
                    MatrixView {
                        width: column.width
                        steps: page.steps
                        onPointed: (matrix, mouse) => {
                            page.pointedAt = matrix
                            page.mouse = mouse
                        }
                    }
                }
                DelegateChoice {
                    roleValue: "beam"
                    BeamSketch { font: page.steps.font }
                }
                DelegateChoice {
                    roleValue: "split"
                    SplitSketch { x: page.indent; font: page.steps.scaled(page.steps.font, 1.2) }
                }
                DelegateChoice {
                    roleValue: "functions" // to be copied
                    TextEdit {
                        required property CalculationPart modelData
                        visible: modelData.isVisible
                        width: column.width
                        topPadding: 4
                        bottomPadding: 4
                        leftPadding: page.indent
                        text: modelData.text
                        textFormat: Text.RichText
                        wrapMode: Text.Wrap
                        readOnly: true
                        selectByMouse: true
                        font: page.steps.scaled(page.steps.font, 1.2)
                        color: page.palette.text
                    }
                }
                DelegateChoice {
                    Text {
                        required property CalculationPart modelData
                        readonly property string kind: modelData.kind
                        visible: modelData.isVisible
                        width: column.width
                        topPadding: kind === "hint" ? 24 : kind === "text" ? 0 : 4
                        bottomPadding: leftPadding ? 4 : 0
                        leftPadding: kind === "formula" || kind === "indented" ? page.indent : 0
                        text: modelData.text
                        textFormat: Text.RichText
                        wrapMode: Text.Wrap
                        font: kind === "formula" ? page.steps.scaled(page.steps.font, 1.2) : page.steps.font
                        color: page.palette.text
                    }
                }
            }
        }
    }
    MouseTip {
        id: tip
        visible: page.visible && page.pointedAt && page.steps.tip
        below: page.pointedAt
        mouse: page.mouse
        Label { text: page.steps.tip; textFormat: Text.RichText; font: page.steps.font }
    }
}
