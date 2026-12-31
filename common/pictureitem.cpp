// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "pictureitem.h"

#include <QPainter>

void pictureItem::setPixmap(const QPixmap &p)
{
    pixmap_ = p;
    setImplicitSize(p.deviceIndependentSize().width(), p.deviceIndependentSize().height());
    update();
    emit changed();
}

void pictureItem::paint(QPainter *p)
{
    p->setRenderHint(QPainter::SmoothPixmapTransform);
    p->drawPixmap(boundingRect(), pixmap_, pixmap_.rect());
}
