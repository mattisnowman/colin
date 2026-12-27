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

#include "tabbar.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionToolBar>

#include "svgicons.h"

tabBar::tabBar(const QString &program, const QIcon &programIcon, QWidget *parent) :
    QToolBar(tr("tabbar"), parent), program(program), programIcon(programIcon)
{
    setFixedHeight(30);
    setMouseTracking(true);
}

void tabBar::setTabs(const QList<tab> &tabs, int current)
{
    this->tabs = tabs;
    this->current = current;
    update();
}

void tabBar::paintEvent(QPaintEvent *)
{
    const int l = tabLength();
    const double tabw = 18;
    const double tabh = height() - 2;
    const QPalette pal = parentWidget()->palette();
    const QPoint mouse = mapFromGlobal(QCursor::pos());

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    QStyleOptionToolBar opt;
    opt.initFrom(this);
    p.fillRect(rect(), palette().brush(QPalette::Window));
    style()->drawControl(QStyle::CE_ToolBar, &opt, &p, this);

    p.save();
    QFont f = p.font();
    f.setPixelSize(height() - 10);
    p.setFont(f);
    p.setPen(palette().color(QPalette::WindowText));
    const QRect right = rect().adjusted(0, 0, -10, 0);
    const QString name = "[" + program + "]";
    const int x = p.boundingRect(right, Qt::AlignRight | Qt::AlignVCenter, name).x() - height();
    if(plusRect().right() < x) // the tabs need the space otherwise
    {
        p.drawText(right, Qt::AlignRight | Qt::AlignVCenter, name);
        programIcon.paint(&p, x, 2, height() - 4, height() - 4);
    }
    p.restore();

    const auto gradient = [&](const QColor &top, const QColor &bottom)
    {
        QLinearGradient g(0, 0, 0, tabh);
        g.setColorAt(0, top);
        g.setColorAt(1, bottom);
        return QBrush(g);
    };
    const QColor window = pal.color(QPalette::Window), mid = pal.color(QPalette::Mid), shadow = pal.color(QPalette::Shadow);
    const QColor line(100, 100, 100);

    if(mapToGlobal(QPoint(0, 0)).y() < 200) // above the page
        p.setTransform(QTransform(1, 0, 0, -1, 0, height()));

    QPainterPath outline;
    outline.cubicTo(tabw / 2, 0, tabw / 2, tabh, tabw, tabh);
    outline.lineTo(l - tabw, tabh);
    outline.cubicTo(l - tabw / 2, tabh, l - tabw / 2, 0, l, 0);

    // the tabs behind the current one
    p.setPen(line);
    for(int i = 0; i < tabs.size(); i++)
    {
        if(i == current)
            continue;
        const QPainterPath behind = outline.translated(distance() * i, 0);
        const bool hovered = behind.contains(p.transform().inverted().map(mouse));
        p.setBrush(hovered ? gradient(window.lighter(120), mid.lighter(120)) : gradient(window, mid));
        p.drawPath(behind);
    }

    // extend the outline of the current tab to the whole width
    outline.translate(distance() * current, 0);
    outline.lineTo(width() + 1, 0);
    outline.lineTo(width() + 1, -1);
    outline.lineTo(-1, -1);
    outline.lineTo(-1, 0);
    outline.closeSubpath();
    p.setPen(shadow);
    p.setBrush(shadow);
    p.drawPath(outline.translated(1, 1));
    p.setPen(line);
    p.setBrush(gradient(window, pal.color(QPalette::Light)));
    p.drawPath(outline);

    p.resetTransform();
    p.setPen(palette().color(QPalette::WindowText));
    const auto button = [&](const QString &icon, const QRect &r)
    { svgIcons::svgIcon(icon).paint(&p, r, Qt::AlignCenter, QIcon::Normal, r.contains(mouse) ? QIcon::On : QIcon::Off); };
    for(int i = 0; i < tabs.size(); i++)
    {
        button("close", closeRect(i));
        tabs[i].icon.paint(&p, QRect(distance() * i + tabw, 9, height() - 18, height() - 18));
        p.drawText(QRect(distance() * i + tabw + height() - 14, 0, l - 2 * height() - 8, height() - 2),
                   Qt::AlignLeft | Qt::AlignVCenter, tabs[i].name);
    }
    button("plus", plusRect());
}

void tabBar::mousePressEvent(QMouseEvent *e)
{
    if(e->button() != Qt::LeftButton)
        return;
    for(int i = 0; i < tabs.size(); i++)
    {
        if(closeRect(i).contains(e->pos()))
        {
            emit closed(i);
            return;
        }
        if(QRect(distance() * i, 0, distance(), height()).contains(e->pos()))
        {
            emit selected(i);
            return;
        }
    }
    if(plusRect().contains(e->pos()))
        emit added();
}

QRect tabBar::closeRect(int i) const
{
    return QRect(distance() * i + tabLength() - height(), 9, height() - 18, height() - 18);
}

QRect tabBar::plusRect() const
{
    return QRect(distance() * (tabs.size() - 1) + tabLength(), 9, height() - 18, height() - 18);
}

static const int overlap = 14;

int tabBar::tabLength() const
{
    return qMin((width() - 60) / qMax(1, int(tabs.size())) + overlap, 180);
}

int tabBar::distance() const
{
    return tabLength() - overlap;
}
