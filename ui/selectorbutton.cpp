// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "selectorbutton.h"

#include "selectorbox.h"

using selectorBox::offset;

selectorButton::selectorButton(const QIcon &icon, QWidget *parent) :
    QAbstractButton(parent)
{
    setIcon(icon);
    setCursor(Qt::ArrowCursor);
    setFocusPolicy(Qt::NoFocus);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setAttribute(Qt::WA_Hover); // paint again when the mouse comes and goes
}

QSize selectorButton::sizeHint() const
{
    const int s = selectorBox::height(fontMetrics()) + offset;
    return QSize(s, s);
}

void selectorButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QRect box = rect().adjusted(offset / 2, offset / 2, -offset / 2, -offset / 2);
    selectorBox::drawBox(&p, box, palette(), isChecked(), underMouse(), isDown());
    icon().paint(&p, box.adjusted(offset, offset, -offset, -offset), Qt::AlignCenter,
                 isCheckable() && !isChecked() ? QIcon::Disabled : QIcon::Normal);
}
