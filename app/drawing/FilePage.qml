// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Common
import Colin

// An open file: its side bar and its viewports
FileView {
    id: page

    required property ColinFile file
    required property ContextMenus menus

    objectTree: tree
    titles: [qsTr("structure"), qsTr("calculation")]
    tabs: [ObjectTree {
        id: tree
        model: page.file.tree
        onClicked: (row, column) => {
            const place = page.file.tree.place(row)
            if (column === 2 && place.list === StructureModel.LoadSets && place.object >= 0)
                page.menus.askColor(place.object)
        }
        onMenuWanted: (row, position) => page.menus.open(page.file.tree.place(row), position)
    }, CalculationPage {
        id: calculation
        steps: page.file.steps
    }]

    Binding { target: page.file.tree; property: "isVisible"; value: tree.visible }
    Binding { target: page.file.steps; property: "isVisible"; value: calculation.visible }

    Item {
        SplitView.fillWidth: true
        SplitView.minimumWidth: 200

        component Frame: ViewportFrame {
            file: page.file
            menus: page.menus
            visible: page.file.visibleViews.includes(number)
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1 // all of the same size
            Layout.preferredHeight: 1
        }
        component Side: ColumnLayout {
            spacing: 0
            visible: children.some(frame => page.file.visibleViews.includes(frame.number))
        }
        RowLayout { // a hidden viewport leaves its place to the others
            anchors.fill: parent
            spacing: 0
            Side {
                Frame { view: page.file.viewports[0] }
                Frame { view: page.file.viewports[2] }
            }
            Side {
                Frame { view: page.file.viewports[1] }
                Frame { view: page.file.viewports[3] }
            }
        }
        NewsPanel { id: news; warnings: page.file.warnings }
        Connections { target: page.file; function onNews(title, icon) { news.show(title, icon) } }
    }
}
