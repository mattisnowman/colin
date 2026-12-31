// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Controls

// A tooltip next to the mouse, on the other side of it if there is no room in the window
TipPanel {
    id: tip

    property Item below     // the mouse is over it
    property point mouse    // there
    default property alias content: column.data
    readonly property point position: below && parent ? below.mapToItem(parent, mouse) : Qt.point(0, 0)

    parent: Overlay.overlay
    x: position.x + 30 + width > Window.width ? Math.max(0, position.x - 30 - width) : position.x + 30
    y: position.y + 30 + height > Window.height ? Math.max(0, position.y - 30 - height) : position.y + 30
    width: column.width + 20
    height: column.height + 16

    Column { id: column; x: 10; y: 8; spacing: 4 }
}
