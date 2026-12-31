// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import Colin

// The context menu of an object
FormMenu {
    required property StructureObject object
    required property ColinFile file

    function show(number, position) {
        object.number = number
        popup(parent, position)
    }
}
