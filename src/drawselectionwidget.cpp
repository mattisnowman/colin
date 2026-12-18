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

#include "drawselectionwidget.h"

#include <QMouseEvent>
#include <QPainter>

#include "colinicons.h"
#include "selectorbox.h"
#include "viewportsettings.h"

using selectorBox::offset;

drawSelectionWidget::drawSelectionWidget(int _id, QWidget *parent) :
    QWidget(parent)
{
    id = _id;
    mouseOver = false;
    mousePressed = false;
    setMouseTracking(true);
}

QList<drawSelectionWidget::cell> drawSelectionWidget::cells() const
{
    const Colin::Element results[] = {Colin::u, Colin::N, Colin::Q, Colin::M};
    const Colin::Element parts[] = {Colin::node, Colin::nload, Colin::bearing, Colin::joint};
    const int h = selectorBox::height(fontMetrics());

    QList<cell> c;
    QRect r(offset, offset, h, h);
    for(const Colin::Element &e : results)
    {
        if(mouseOver || viewPortSettings::instance().elements(id).testFlag(e))
        {
            c.append(cell(e, r));
            r.translate(h + offset, 0);
        }
    }
    if(c.isEmpty()) // something has to be there for the mouse
        c.append(cell(Colin::voidView, r));
    if(mouseOver)
    {
        r.moveTo(offset, h + 2 * offset);
        for(const Colin::Element &e : parts)
        {
            c.append(cell(e, r));
            r.translate(h + offset, 0);
        }
    }
    return c;
}

QSize drawSelectionWidget::sizeHint() const
{
    QRect all;
    for(const cell &c : cells())
        all |= c.rect;
    return QSize(all.right() + 1 + offset, all.bottom() + 1 + offset);
}

void drawSelectionWidget::drawLetter(QPainter *p, const QRect &rect, const QString &letter, const Colin::Color &c, bool active)
{
    p->setPen(palette().color(active ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
    p->drawText(rect, Qt::AlignCenter, letter);
    if(active) // the color of the diagram
        p->fillRect(QRect(rect.left() + offset, rect.bottom() - offset + 1, rect.width() - 2 * offset + 1, 2),
                    viewPortSettings::instance().color(c));
}

void drawSelectionWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QPoint mouse = mapFromGlobal(QCursor::pos());

    if(mouseOver)
        selectorBox::drawFrame(&p, rect(), palette());

    for(const cell &c : cells())
    {
        const bool active = c.element != Colin::voidView && viewPortSettings::instance().elements(id).testFlag(c.element);
        const bool hover = mouseOver && c.rect.contains(mouse);
        selectorBox::drawBox(&p, c.rect, palette(), active, hover, mousePressed);

        QIcon icon;
        switch(c.element)
        {
        case Colin::u:
            drawLetter(&p, c.rect, tr("u"), Colin::C_Beam, active);
            continue;
        case Colin::N:
            drawLetter(&p, c.rect, tr("N"), Colin::C_Np, active);
            continue;
        case Colin::Q:
            drawLetter(&p, c.rect, tr("Q"), Colin::C_Qp, active);
            continue;
        case Colin::M:
            drawLetter(&p, c.rect, tr("M"), Colin::C_Mp, active);
            continue;
        case Colin::node:
            icon = colinIcons::instance().icon(Colin::drawNode);
            break;
        case Colin::nload:
            icon = colinIcons::instance().icon(Colin::drawNLoad);
            break;
        case Colin::bearing:
            icon = colinIcons::instance().icon(Colin::drawBearing);
            break;
        case Colin::joint:
            icon = colinIcons::instance().icon(Colin::drawJoint);
            break;
        default:
            icon = colinIcons::instance().icon(Colin::Close);
            break;
        }
        icon.paint(&p, c.rect.adjusted(offset, offset, -offset, -offset), Qt::AlignCenter, active ? QIcon::Normal : QIcon::Disabled);
    }
}

void drawSelectionWidget::mouseMoveEvent(QMouseEvent *)
{
    update();
}

void drawSelectionWidget::mousePressEvent(QMouseEvent *e)
{
    if(e->button() == Qt::LeftButton)
        mousePressed = true;
    update();
}

void drawSelectionWidget::mouseReleaseEvent(QMouseEvent *e)
{
    if(e->button() != Qt::LeftButton || !mousePressed)
        return;
    mousePressed = false;
    update();
    for(const cell &c : cells())
    {
        if(c.rect.contains(e->pos()))
        {
            Colin::Elements shown = viewPortSettings::instance().elements(id);
            shown ^= c.element;
            viewPortSettings::instance().setElements(id, shown);
            return;
        }
    }
}

void drawSelectionWidget::enterEvent(QEnterEvent *)
{
    // Qt 6 resends Enter while the mouse is still inside (e.g. when a
    // tooltip window appears or disappears), only react to real changes
    if(mouseOver)
        return;
    mouseOver = true;
    setFixedSize(sizeHint());
    update();
}

void drawSelectionWidget::leaveEvent(QEvent *)
{
    if(!mouseOver)
        return;
    mouseOver = false;
    mousePressed = false;
    setFixedSize(sizeHint());
    update();
}
