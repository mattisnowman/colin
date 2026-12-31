// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Common

// A file: the side bar with several tabs, and the drawing. The side bar has the same width in all files
SplitView {
    id: split

    required property ProgramActions actions
    required property ObjectTree objectTree // in the first tab
    property list<string> titles
    property alias tabs: stack.data

    Connections {
        target: split.actions.editInTree
        enabled: split.visible
        function onTriggered() {
            bar.currentIndex = 0
            split.objectTree.editSelection()
        }
    }

    Page {
        id: sideBar
        visible: WindowSettings.showsSideBar
        SplitView.preferredWidth: WindowSettings.sideBarWidth
        SplitView.minimumWidth: 100
        onWidthChanged: if (split.resizing) WindowSettings.sideBarWidth = width
        header: TabBar {
            id: bar
            Repeater { model: split.titles; TabButton { required property string modelData; text: modelData; width: implicitWidth + 20 } }
        }
        background: Rectangle { color: sideBar.palette.base }
        StackLayout { id: stack; anchors.fill: parent; currentIndex: bar.currentIndex }
    }
}
