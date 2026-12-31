// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQml.Models
import QtQuick
import QtQuick.Controls
import Common
import ColinCs

// The window of Colin-cs
ProgramWindow {
    id: window

    actions: CsActions { id: cs; questions: window.questions }
    pages: DelegateChooser {
        role: "page"
        DelegateChoice { roleValue: "settings"; CsSettings { program: cs.csProgram; actions: cs } }
        DelegateChoice { FilePage { actions: cs } }
    }

    menuBar: MenuBar {
        visible: !cs.fullScreen.checked
        FileMenu { actions: cs }
        Menu {
            title: qsTr("&edit")
            width: 340
            ActionItem { action: cs.undo }
            ActionItem { action: cs.redo }
            MenuSeparator {}
            ActionItem { action: cs.copy }
            ActionItem { action: cs.cut }
            ActionItem { action: cs.paste }
            ActionItem { action: cs.copyForColin }
            MenuSeparator {}
            ActionItem { action: cs.selectAll }
            MenuSeparator {}
            ActionItem { action: cs.editInTree }
            ActionItem { action: cs.rotate }
            ActionItem { action: cs.round }
            ActionItem { action: cs.switchHoles }
            ActionItem { action: cs.deleteSelection }
            MenuSeparator {}
            ActionItem { action: cs.symmetricX }
            ActionItem { action: cs.symmetricY }
            MenuSeparator {}
            ActionItem { action: cs.settings }
        }
        Menu {
            title: qsTr("&view")
            width: 340
            ActionItem { action: cs.zoomAll }
            ActionItem { action: cs.zoomIn }
            ActionItem { action: cs.zoomOut }
            MenuSeparator {}
            ActionItem { action: cs.snap }
            MenuSeparator {}
            ActionItem { action: cs.sideBar }
            ActionItem { action: cs.fullScreen }
        }
        AboutMenu { program: cs.csProgram; about: qsTr("Colin-cs calculates cross sections the way it is done on paper.\n\nPartner of Colin.") }
    }

    toolBar: [
        ToolBarGroup {
            ToolBarButton { action: cs.sideBar }
            ToolSeparator { height: 30 }
            ToolBarButton { action: cs.rectangle }
            ToolBarButton { action: cs.circle }
            ToolBarButton { action: cs.sector }
            ToolBarButton { action: cs.polygon }
            ToolBarButton { action: cs.drawHoles }
            ToolSeparator { height: 30 }
            ToolBarButton { action: cs.symmetricX }
            ToolBarButton { action: cs.symmetricY }
            ToolSeparator { height: 30 }
            ToolBarButton { action: cs.round }
            ToolBarButton { action: cs.rotate }
            ToolSeparator { height: 30 }
        },
        ToolBarGroup {
            ToolBarButton { action: cs.undo }
            ToolBarButton { action: cs.redo }
            ToolSeparator { height: 30 }
        },
        ToolBarGroup {
            ToolBarButton { action: cs.copy }
            ToolBarButton { action: cs.cut }
            ToolBarButton { action: cs.paste }
            ToolSeparator { height: 30 }
        },
        ToolBarGroup {
            ToolBarButton { action: cs.move }
            ToolBarButton { action: cs.select }
            ToolSeparator { height: 30 }
            ToolBarButton { action: cs.zoomAll }
        },
        ToolBarGroup {
            ToolBarButton { action: cs.copyForColin }
            ToolSeparator { height: 30 }
            ToolBarButton {
                action: cs.snap
                panel: SnapPanel {
                    program: cs.csProgram
                    choices: [
                        ToolPanel.Choice { value: SectionView.Grid; text: qsTr("grid"); picture: "grid" },
                        ToolPanel.Choice { value: SectionView.Points; text: qsTr("points"); picture: "point" },
                        ToolPanel.Choice { value: SectionView.Orthogonal; text: qsTr("orthogonal"); picture: "orthogonal" }
                    ]
                }
            }
        }
    ]

    NumberDialog {
        id: angle
        title: qsTr("rotate")
        question: qsTr("Angle in degrees, counterclockwise:")
        from: -360
        to: 360
        decimals: 2
        onChosen: degrees => cs.file.rotate(degrees)
    }
    Connections { target: cs.rotate; function onTriggered() { angle.ask(90) } }
}
