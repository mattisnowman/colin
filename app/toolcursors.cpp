// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "toolcursors.h"

#include <QGuiApplication>
#include <QPainter>

#include "colinicons.h"
#include "viewportsettings.h"

const int iconSize = 32;

static QPixmap emptyPicture(int width, int height)
{
    QPixmap picture(width, height);
    picture.fill(Qt::transparent);
    return picture;
}

QCursor toolCursor(Colin::Action tool)
{
    if(tool == Colin::DrawMove)
        return Qt::OpenHandCursor;
    if(tool == Colin::DrawSelect)
        return Qt::ArrowCursor;
    if(tool == Colin::DrawBeam || tool == Colin::DrawNode)
        return Qt::BlankCursor; // there are lines through the mouse
    if((tool & Colin::DrawZoom) == Colin::DrawZoom)
    {
        const QString icon = colinIcons::icon(tool == Colin::DrawZoomRect ? Colin::DrawZoom : tool);
        return QCursor(svgIcons::pixmap(icon, iconSize, qApp->devicePixelRatio()), 22, 10);
    }

    // a cross with the icon next to it
    const int middle = 15;
    QPixmap picture = emptyPicture(middle + iconSize, middle + iconSize);
    QPainter p(&picture);
    p.setPen(viewPortSettings::instance().ink());
    p.drawLine(middle, 0, middle, middle * 2);
    p.drawLine(0, middle, middle * 2, middle);
    p.drawRect(middle - 3, middle - 3, 6, 6);
    p.drawPixmap(middle, middle, svgIcons::pixmap(colinIcons::icon(tool), iconSize));
    p.end();
    return QCursor(picture, middle, middle);
}

QCursor dragCursor(const QString &icon)
{
    QPixmap picture = emptyPicture(3 * iconSize, iconSize); // the hand is in the middle
    QPainter p(&picture);
    p.drawPixmap(iconSize, 0, svgIcons::pixmap(colinIcons::icon(Colin::DrawMove), iconSize));
    p.drawPixmap(2 * iconSize, 0, svgIcons::pixmap(icon, iconSize));
    p.end();
    return QCursor(picture);
}
