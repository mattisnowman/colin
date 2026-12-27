// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SELECTORBOX_H
#define SELECTORBOX_H

#include <QFontMetrics>
#include <QPainter>
#include <QPalette>

/* the look of the selectors in the top left corner of the viewport,
 * shared by combinationSelector, drawSelectionWidget and selectorButton */
namespace selectorBox
{
    const int offset = 4; // around and between the boxes

    inline int height(const QFontMetrics &fm)
    {
        return fm.height() + 2 * offset;
    }

    // behind all the boxes, as long as the mouse is over the selector
    inline void drawFrame(QPainter *p, const QRect &rect, const QPalette &palette)
    {
        p->setPen(palette.color(QPalette::Dark));
        p->setBrush(palette.color(QPalette::Window));
        p->drawRect(rect.adjusted(0, 0, -1, -1));
    }

    inline void drawBox(QPainter *p, const QRect &rect, const QPalette &palette, bool active, bool hover, bool pressed)
    {
        QLinearGradient backG(0, rect.top(), 0, rect.bottom());
        backG.setColorAt(hover && pressed ? 1 : 0, palette.color(QPalette::Light));
        backG.setColorAt(hover && pressed ? 0 : 1, palette.color(QPalette::Window));
        p->setPen(QPen(palette.color(active ? QPalette::Highlight : QPalette::Dark), hover ? 2 : 1));
        p->setBrush(backG);
        p->drawRect(rect);
    }
} // namespace selectorBox

#endif // SELECTORBOX_H
