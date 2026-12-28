// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TEXTTOOLTIP_H
#define TEXTTOOLTIP_H

#include "abstractcolintooltip.h"

/* Only a text next to the mouse, which can be HTML */
class textToolTip : public abstractColinToolTip
{
public:
    explicit textToolTip(QWidget *parent) :
        abstractColinToolTip(parent) { setContentsMargins(10, 8, 10, 8); }

    void showText(const QString &text) // hidden without one
    {
        setText(text);
        adjustSize();
        place();
        setVisible(!text.isEmpty());
    }

    QSize sizeHint() const { return QLabel::sizeHint(); } // there is no layout
};

#endif // TEXTTOOLTIP_H
