// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colinpushbuttonpart.h"

void ColinPushButtonPart::paintEvent(QPaintEvent *)
{
    QStyleOptionButton option;
    initStyleOption(&option);

    QPainter painter(this);

    option.rect = QRect(QPoint(0, 0), this->size());
    if((pos & ColinPushButtonPart::Left) == ColinPushButtonPart::Left)
    {
        painter.translate(-4, 0);
        option.rect.setWidth(option.rect.width() + 4);
    }

    if((pos & ColinPushButtonPart::Right) == ColinPushButtonPart::Right)
    {
        option.rect.setWidth(option.rect.width() + 4);
    }

    if((pos & ColinPushButtonPart::Up) == ColinPushButtonPart::Up)
    {
        painter.translate(0, -4);
        option.rect.setHeight(option.rect.height() + 4);
    }

    if((pos & ColinPushButtonPart::Bottom) == ColinPushButtonPart::Bottom)
    {
        option.rect.setHeight(option.rect.height() + 4);
    }

    style()->drawControl(QStyle::CE_PushButton, &option, &painter, this);
}

void ColinPushButtonPart::setCutted(ColinPushButtonPart::Position pos_, bool cuted)
{
    if(cuted)
        pos = static_cast<ColinPushButtonPart::Position>(pos | pos_);
    else
        pos = static_cast<ColinPushButtonPart::Position>(pos & ~pos_);
}
