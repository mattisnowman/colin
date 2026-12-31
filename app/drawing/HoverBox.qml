// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick

// A box in the drawing that only shows what is chosen, and all choices under the mouse
Rectangle {
    id: box

    default property alias content: inside.data
    readonly property int gap: 4
    readonly property bool isOpen: hover.hovered
    readonly property point mouse: hover.point.position

    width: inside.childrenRect.width + 2 * gap
    height: inside.childrenRect.height + 2 * gap
    color: isOpen ? palette.window : "transparent"
    border { color: palette.dark; width: isOpen ? 1 : 0 }

    HoverHandler { id: hover; cursorShape: Qt.ArrowCursor; blocking: true } // the drawing below does not get the mouse
    Item { id: inside; x: box.gap; y: box.gap }
}
