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

#include "clsselector.h"

#include <QMouseEvent>
#include <QPainter>

#include "filelist.h"
#include "loadsetmenu.h"

static const int offset = 4;
static const int maxCases = 3; // without the mouse

clsSelector::clsSelector(QWidget *parent) :
    QWidget(parent)
{
    tw = 0;
    allowed = true;
    mouseOver = false;
    mousePressed = false;
    setMouseTracking(true);

    connect(&filelist::instance(), SIGNAL(currentChanged(wgv_tw*)),
                                          this, SLOT(setTw(wgv_tw*)));

    actualize();
}

void clsSelector::dumpTw(QObject *o)
{
    if(o == tw)
    {
        tw = 0;
        actualize();
    }
}

void clsSelector::setTw(wgv_tw *t)
{
    if(tw)
        tw->disconnect(this);
    tw = t;
    if(tw)
    {
        connect(tw, SIGNAL(destroyed(QObject*)), this, SLOT(dumpTw(QObject*)));
        connect(tw, SIGNAL(addedCLS(int)), this, SLOT(actualize()));
        connect(tw, SIGNAL(changedCLS(int)), this, SLOT(actualize()));
        connect(tw, SIGNAL(erasedCLS(int)), this, SLOT(actualize()));
        connect(tw, SIGNAL(changedActiveCLS()), this, SLOT(actualize()));
    }
    actualize();
}

void clsSelector::allowToShow(bool allow)
{
    if(allow == allowed)
        return;
    allowed = allow;
    actualize();
}

void clsSelector::actualize()
{
    setFixedSize(sizeHint());
    setVisible(allowed && tw && tw->cls_n() > 0);
    update();
    emit resized();
}

QList<clsSelector::row> clsSelector::rows() const
{
    QList<row> r;
    if(!tw)
        return r;
    for(int i = 0; i < tw->cls_n(); i++)
        if(mouseOver || tw->isActiveCLS(i))
            r.append(row(tw->cls(i).name(), i));
    if(r.isEmpty())
        r.append(row(tr("cls"), -1));
    if(!mouseOver && r.size() > maxCases)
    {
        const int others = r.size() - (maxCases - 1);
        while(r.size() > maxCases - 1)
            r.removeLast();
        r.append(row(tr("and %1 other!").arg(others), -1));
    }
    return r;
}

QRect clsSelector::rowRect(const int &i) const
{
    const int h = fontMetrics().height() + 2 * offset;
    return QRect(offset, offset + i * (h + offset), width() - 2 * offset, h);
}

QSize clsSelector::sizeHint() const
{
    const QList<row> r = rows();
    int w = 0;
    for(int i = 0; i < r.size(); i++)
        w = qMax(w, fontMetrics().horizontalAdvance(r.at(i).text));
    const int h = fontMetrics().height() + 2 * offset;
    return QSize(w + h + 5 * offset, r.size() * (h + offset) + offset);
}

void clsSelector::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QPoint mouse = mapFromGlobal(QCursor::pos());

    if(mouseOver)
    {
        p.setPen(palette().color(QPalette::Dark));
        p.setBrush(palette().color(QPalette::Window));
        p.drawRect(rect().adjusted(0, 0, -1, -1));
    }

    const QList<row> r = rows();
    for(int i = 0; i < r.size(); i++)
    {
        const QRect rect = rowRect(i);
        const bool active = r.at(i).cls < 0 || tw->isActiveCLS(r.at(i).cls);
        const bool hover = mouseOver && r.at(i).cls >= 0 && rect.contains(mouse);

        QLinearGradient backG(0, rect.top(), 0, rect.bottom());
        backG.setColorAt(hover && mousePressed ? 1 : 0, palette().color(QPalette::Light));
        backG.setColorAt(hover && mousePressed ? 0 : 1, palette().color(QPalette::Window));
        p.setPen(QPen(palette().color(active ? QPalette::Highlight : QPalette::Dark), hover ? 2 : 1));
        p.setBrush(backG);
        p.drawRect(rect);

        const QRect iconRect = QRect(rect.topLeft(), QSize(rect.height(), rect.height())).adjusted(offset, offset, -offset, -offset);
        loadSetMenu::setsIcon(true).paint(&p, iconRect, Qt::AlignCenter, active ? QIcon::Normal : QIcon::Disabled);
        p.setPen(palette().color(active ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
        p.drawText(rect.adjusted(rect.height() + offset, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, r.at(i).text);
    }
}

void clsSelector::mouseMoveEvent(QMouseEvent *)
{
    update();
}

void clsSelector::mousePressEvent(QMouseEvent *e)
{
    if(e->button() == Qt::LeftButton)
        mousePressed = true;
    update();
}

void clsSelector::mouseReleaseEvent(QMouseEvent *e)
{
    if(e->button() != Qt::LeftButton || !mousePressed)
        return;
    mousePressed = false;
    update();
    const QList<row> r = rows();
    for(int i = 0; i < r.size(); i++)
    {
        if(r.at(i).cls >= 0 && rowRect(i).contains(e->pos()))
        {
            tw->setActiveCLS(r.at(i).cls, !tw->isActiveCLS(r.at(i).cls));
            return;
        }
    }
}

void clsSelector::enterEvent(QEnterEvent *)
{
    // Qt 6 resends Enter while the mouse is still inside, see drawSelectionWidget
    if(mouseOver)
        return;
    mouseOver = true;
    actualize();
}

void clsSelector::leaveEvent(QEvent *)
{
    if(!mouseOver)
        return;
    mouseOver = false;
    mousePressed = false;
    actualize();
}
