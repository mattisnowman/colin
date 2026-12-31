// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick.Controls
import Common

// An entry of a menu. Without a picture its text is still below the other ones
MenuItem {
    property string picture

    icon { source: (enabled ? Icons.path : Icons.offPath) + picture; color: "transparent" }
}
