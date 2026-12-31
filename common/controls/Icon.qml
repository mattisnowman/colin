// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import Common

// An icon of the program that is not in a button or a menu
Image {
    property string name

    visible: name
    width: 24
    height: width
    sourceSize { width: width; height: width }
    source: (enabled ? Icons.path : Icons.offPath) + name
}
