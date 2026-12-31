// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

pragma Singleton
import QtQml

// An open cell of a list writes its text before something else uses the values
QtObject {
    signal write
}
