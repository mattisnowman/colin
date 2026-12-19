/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 *
 * http://www.gnu.org/licenses/.
 *
 * Author: Matthias Rauter
 *
 ***********************************************************/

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
