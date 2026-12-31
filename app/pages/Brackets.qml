// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma ComponentBehavior: Bound
import QtQuick

// Around a matrix
Item {
    id: brackets

    component Line: Rectangle { width: 2; height: 2; color: brackets.palette.text }
    component Bracket: Item {
        id: bracket
        property int line: 0 // its place
        width: 5
        height: brackets.height
        Line { width: 5 }
        Line { x: bracket.line; height: bracket.height }
        Line { y: bracket.height - 2; width: 5 }
    }
    Bracket {}
    Bracket { x: brackets.width - width; line: 3 }
}
