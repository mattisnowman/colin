// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQml.Models
import QtQuick
import QtQuick.Controls
import Common
import Colin

// The window of Colin
ProgramWindow {
    id: window

    actions: ColinActions { id: colin; questions: window.questions }
    pages: DelegateChooser {
        role: "page"
        DelegateChoice { roleValue: "library"; LibraryPage { program: colin.colinProgram } }
        DelegateChoice { roleValue: "settings"; ColinSettings { program: colin.colinProgram; actions: colin } }
        DelegateChoice { FilePage { actions: colin; menus: contextMenus } }
    }

    ContextMenus { id: contextMenus; actions: colin }

    menuBar: MenuBar {
        visible: !colin.fullScreen.checked
        FileMenu { actions: colin }
        Menu {
            title: qsTr("&edit")
            width: 340
            ActionItem { action: colin.undo }
            ActionItem { action: colin.redo }
            MenuSeparator {}
            ActionItem { action: colin.copy }
            ActionItem { action: colin.copyWithBase }
            ActionItem { action: colin.cut }
            ActionItem { action: colin.cutWithBase }
            ActionItem { action: colin.paste }
            MenuSeparator {}
            ActionItem { action: colin.selectAll }
            ActionItem { action: colin.invertSelection }
            ActionItem { action: colin.deselectAll }
            MenuSeparator {}
            ActionItem { action: colin.deleteSelection }
            MenuSeparator {}
            ActionItem { action: colin.library }
            ActionItem { action: colin.settings }
        }
        Menu {
            title: qsTr("&view")
            width: 340
            ActionItem { action: colin.zoomAll }
            ActionItem { action: colin.zoomIn }
            ActionItem { action: colin.zoomOut }
            MenuSeparator {}
            ActionItem { action: colin.snap }
            MenuSeparator {}
            ActionItem { action: colin.sideBar }
            ActionItem { action: colin.allViewports }
            ActionItem { action: colin.fullScreen }
        }
        Menu {
            title: qsTr("&calculation")
            width: 340
            ActionItem { action: colin.calculate }
            ActionItem { action: colin.calculateAlways }
            MenuSeparator {}
            ActionItem { action: colin.firstOrder }
            ActionItem { action: colin.secondOrder }
            MenuSeparator {}
            ActionItem { action: colin.copyResults }
        }
        AboutMenu { program: colin.colinProgram; about: qsTr("Named after Colin from \"Mostly Harmless\" by Douglas Adams.") }
    }

    toolBar: [
        ToolBarGroup {
            ToolBarButton { action: colin.sideBar }
            ToolSeparator { height: 30 }
            ToolBarButton { action: colin.nodes }
            ToolBarButton { action: colin.beams }
            ToolBarButton {
                action: colin.supports
                panel: DrawingPanel {
                    action: colin.supports
                    areSwitches: true
                    always: Draw.DrawSupport
                    choices: [
                        DrawingPanel.Choice { value: Draw.DrawSupportH; text: qsTr("horizontal") },
                        DrawingPanel.Choice { value: Draw.DrawSupportV; text: qsTr("vertical") },
                        DrawingPanel.Choice { value: Draw.DrawSupportM; text: qsTr("rotation") }
                    ]
                }
            }
            ToolBarButton {
                action: colin.hinges
                panel: DrawingPanel {
                    action: colin.hinges
                    choices: [
                        DrawingPanel.Choice { value: Draw.DrawJointN; text: qsTr("normal force") },
                        DrawingPanel.Choice { value: Draw.DrawJointQ; text: qsTr("shear force") },
                        DrawingPanel.Choice { value: Draw.DrawJointM; text: qsTr("moment") }
                    ]
                }
            }
            ToolBarButton {
                action: colin.loads
                panel: DrawingPanel {
                    action: colin.loads
                    choices: [
                        DrawingPanel.Choice { value: Draw.DrawNLoad; text: qsTr("load on node") },
                        DrawingPanel.Choice { value: Draw.DrawMoment; text: qsTr("moment") },
                        DrawingPanel.Choice { value: Draw.DrawULoad; text: qsTr("uniform load") },
                        DrawingPanel.Choice { value: Draw.DrawILoad; text: qsTr("increasing load") },
                        DrawingPanel.Choice { value: Draw.DrawDLoad; text: qsTr("decreasing load") },
                        DrawingPanel.Choice { value: Draw.DrawTemp; text: qsTr("temperature") },
                        DrawingPanel.Choice { value: Draw.DrawDoubleLoad; text: qsTr("double force") },
                        DrawingPanel.Choice { value: Draw.DrawDoubleMoment; text: qsTr("double moment") },
                        DrawingPanel.Choice { value: Draw.DrawDisplacement; text: qsTr("forced displacement") },
                        DrawingPanel.Choice { value: Draw.DrawRotation; text: qsTr("forced rotation") }
                    ]
                }
            }
            ToolSeparator { height: 30 }
        },
        ToolBarGroup {
            ToolBarButton { action: colin.undo }
            ToolBarButton { action: colin.redo }
            ToolSeparator { height: 30 }
        },
        ToolBarGroup {
            ToolBarButton { action: colin.copy }
            ToolBarButton { action: colin.cut }
            ToolBarButton { action: colin.paste }
            ToolSeparator { height: 30 }
        },
        ToolBarGroup {
            ToolBarButton { action: colin.move }
            ToolBarButton { action: colin.select }
            ToolSeparator { height: 30 }
            ToolBarButton { action: colin.zoomAll }
            ToolBarButton {
                action: colin.zoom
                panel: DrawingPanel {
                    action: colin.zoom
                    choices: [
                        DrawingPanel.Choice { value: Draw.DrawZoomIn; text: qsTr("zoom in") },
                        DrawingPanel.Choice { value: Draw.DrawZoomOut; text: qsTr("zoom out") },
                        DrawingPanel.Choice { value: Draw.DrawZoomRect; text: qsTr("zoom area") }
                    ]
                }
            }
            ToolBarButton { action: colin.scales; onlyPanel: true; panel: ScalePanel { actions: colin } }
        },
        ToolBarGroup {
            ToolBarButton {
                action: colin.calculate
                panel: DropDown {
                    id: theories
                    ActionButton { action: colin.firstOrder; panel: theories; pictureSize: 32 }
                    ActionButton { action: colin.secondOrder; panel: theories; pictureSize: 32 }
                }
            }
            ToolBarButton { action: colin.calculateAlways }
            ToolSeparator { height: 30 }
            ToolBarButton {
                action: colin.snap
                panel: SnapPanel {
                    program: colin.colinProgram
                    choices: [
                        SnapChoice { value: Snap.CatchedGrid; text: qsTr("grid") },
                        SnapChoice { value: Snap.CatchedNode; text: qsTr("nodes") },
                        SnapChoice { value: Snap.CatchedCrossing; text: qsTr("crossings") },
                        SnapChoice { value: Snap.CatchedMiddle; text: qsTr("middle of beams") },
                        SnapChoice { value: Snap.CatchedBeam; text: qsTr("beams") },
                        SnapChoice { value: Snap.CatchedOrthoGlob; text: qsTr("orthogonal") },
                        SnapChoice { value: Snap.CatchedOrthoLokal; text: qsTr("orthogonal to beams") }
                    ]
                }
            }
            ToolBarButton { action: colin.viewports; onlyPanel: true; panel: ViewPanel { actions: colin } }
        }
    ]
    component SnapChoice: ToolPanel.Choice { picture: ViewSettings.snapIcon(value) }
}
