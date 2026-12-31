// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick.Controls
import QtQuick.Dialogs
import Common

// The last menu
Menu {
    id: aboutMenu

    required property Program program
    required property string about

    title: qsTr("&about")
    MenuItem { text: aboutMenu.program.name; onTriggered: message.open() }
    MenuItem { text: "Qt"; onTriggered: aboutMenu.program.aboutQt() }

    MessageDialog {
        id: message
        title: aboutMenu.program.name
        text: aboutMenu.about + "\n\n"
            + qsTr("This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License "
                 + "as published by the Free Software Foundation; either version 3 of the License, or (at your option) any later version.\n\n"
                 + "This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty "
                 + "of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See http://www.gnu.org/licenses/.")
    }
}
