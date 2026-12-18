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

#include "colintooltip.h"

colinToolTip::colinToolTip(QWidget *parent) :
    abstractColinToolTip(parent)
{
    QGridLayout *layout = new QGridLayout(this);

    title = new QLabel("", this);
    icon = new QLabel("", this);
    description = new QLabel("", this);
    shortcut = new QLabel(tr("shortcut") + ":", this);
    sequence = new QLabel("", this);
    QFont f = title->font();
    f.setBold(true);
    f.setPointSizeF(f.pointSizeF() * 1.25);
    title->setFont(f);

    icon->setFixedSize(QSize(40, 40));
    description->setWordWrap(true);
    description->setFixedWidth(320);
    shortcut->setEnabled(false); // less important

    layout->setContentsMargins(14, 12, 14, 12);
    layout->setHorizontalSpacing(12);
    layout->setVerticalSpacing(10);
    layout->setColumnStretch(1, 1);

    layout->addWidget(icon, 0, 0, 1, 1);
    layout->addWidget(title, 0, 1, 1, 2);
    layout->addWidget(description, 1, 0, 1, 3);
    layout->addWidget(shortcut, 2, 0, 1, 2);
    layout->addWidget(sequence, 2, 2, 1, 1, Qt::AlignRight);
}

void colinToolTip::popup(const QString &title, const QString &text_, const QIcon &icon,
                         const QKeySequence &shortcut_, const QPoint &pos, bool r)
{
    move(pos);
    this->title->setText(title);
    this->description->setText(text_);
    this->icon->setPixmap(icon.pixmap(this->icon->size()));
    if(shortcut_ != QKeySequence())
    {
        this->sequence->setPixmap(colinIcons::instance().icon(shortcut_));
        this->sequence->show();
        this->shortcut->show();
    }
    else
    {
        this->sequence->hide();
        this->shortcut->hide();
    }
    this->show();
    this->adjustSize();
    if(r)
        this->move(this->geometry().left() - this->width() + 40, this->geometry().top());
}
