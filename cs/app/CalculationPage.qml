// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import Common
import ColinCs

// All steps of the calculation, the rows of the tables are linked with the drawing
PaperPage {
    id: sheet

    required property CsFile file

    contentHeight: text.height + 20

    CalculationReport {
        id: report
        file: sheet.file
        page: text.textDocument
        isVisible: sheet.visible
        onShowsOther: sheet.scrollTo(0)
    }
    Repeater {
        model: report.hovered
        Rectangle { required property rect modelData; x: text.x + modelData.x; y: text.y + modelData.y; width: modelData.width; height: modelData.height; color: Qt.alpha(sheet.palette.text, 0.1) }
    }
    TextEdit {
        id: text
        x: 20
        width: sheet.width - 40
        textFormat: TextEdit.RichText
        wrapMode: TextEdit.Wrap
        readOnly: true
        selectByMouse: true
        font: report.font
        color: sheet.palette.text
        onLinkActivated: link => link === "choose" ? parts.popup() : report.select(Number(link))

        HoverHandler {
            cursorShape: text.hoveredLink ? Qt.PointingHandCursor : Qt.IBeamCursor
            onPointChanged: if (hovered) report.hover(point.position)
            onHoveredChanged: if (!hovered) report.leave()
        }
    }
    Menu {
        id: parts
        Repeater {
            model: report.parts
            PictureItem {
                required property var modelData
                required property int index
                text: modelData.name
                picture: modelData.icon
                onTriggered: report.select(index)
            }
        }
    }
}
