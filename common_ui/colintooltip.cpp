// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
        this->sequence->setPixmap(svgIcons::keys(shortcut_));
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
