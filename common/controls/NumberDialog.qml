// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import Common

// Asks for a number
QuestionDialog {
    id: dialog

    property real from
    property real to
    property int decimals
    readonly property real number: text.trim() ? Number(text.replace(",", ".")) : NaN
    signal chosen(real number)

    function ask(suggestion) {
        text = Number(suggestion.toFixed(decimals))
        open()
    }

    isPossible: number >= from && number <= to
    onAccepted: chosen(Number(number.toFixed(decimals)))
}
