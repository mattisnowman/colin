// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma Singleton
import QtCore
import QtQuick

// How the window was at the end of the program
Settings {
    category: "MainWindow"
    property rect area // without being maximized
    property bool isMaximized: false
    property bool showsSideBar: true
    property int sideBarWidth: 500
}
