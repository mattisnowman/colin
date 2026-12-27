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

#include "combinationselector.h"

#include <QPainter>

#include "loadsetmenu.h"
#include "selectorbox.h"

using selectorBox::offset;
static const int maxCases = 3; // without the mouse

combinationSelector::combinationSelector(Structure *tw, QWidget *parent) :
    selector(parent),
    tw(tw)
{
    allowed = true;

    connect(tw, SIGNAL(addedCombination(int)), this, SLOT(actualize()));
    connect(tw, SIGNAL(changedCombination(int)), this, SLOT(actualize()));
    connect(tw, SIGNAL(erasedCombination(int)), this, SLOT(actualize()));
    connect(tw, SIGNAL(changedActiveCombination()), this, SLOT(actualize()));

    actualize();
}

void combinationSelector::allowToShow(bool allow)
{
    if(allow == allowed)
        return;
    allowed = allow;
    actualize();
}

void combinationSelector::actualize()
{
    selector::actualize();
    setVisible(allowed && tw->combination_n() > 0);
    emit resized();
}

QList<combinationSelector::row> combinationSelector::rows() const
{
    QList<row> r;
    for(int i = 0; i < tw->combination_n(); i++)
        if(mouseOver || tw->isActiveCombination(i))
            r.append(row(tw->combination(i).name(), i));
    if(r.isEmpty())
        r.append(row(tr("no combination"), -1));
    if(!mouseOver && r.size() > maxCases)
    {
        const int others = r.size() - (maxCases - 1);
        while(r.size() > maxCases - 1)
            r.removeLast();
        r.append(row(tr("and %1 more").arg(others), -1));
    }
    return r;
}

QRect combinationSelector::rowRect(const int &i) const
{
    const int h = selectorBox::height(fontMetrics());
    return QRect(offset, offset + i * (h + offset), width() - 2 * offset, h);
}

QSize combinationSelector::sizeHint() const
{
    const QList<row> r = rows();
    int w = 0;
    for(int i = 0; i < r.size(); i++)
        w = qMax(w, fontMetrics().horizontalAdvance(r.at(i).text));
    const int h = selectorBox::height(fontMetrics());
    return QSize(w + h + 5 * offset, r.size() * (h + offset) + offset);
}

void combinationSelector::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const QPoint mouse = mapFromGlobal(QCursor::pos());

    if(mouseOver)
        selectorBox::drawFrame(&p, rect(), palette());

    const QList<row> r = rows();
    for(int i = 0; i < r.size(); i++)
    {
        const QRect rect = rowRect(i);
        const bool active = r.at(i).combination < 0 || tw->isActiveCombination(r.at(i).combination);
        const bool hover = mouseOver && r.at(i).combination >= 0 && rect.contains(mouse);

        selectorBox::drawBox(&p, rect, palette(), active, hover, mousePressed);

        const QRect iconRect = QRect(rect.topLeft(), QSize(rect.height(), rect.height())).adjusted(offset, offset, -offset, -offset);
        loadSetMenu::setsIcon(true).paint(&p, iconRect, Qt::AlignCenter, active ? QIcon::Normal : QIcon::Disabled);
        p.setPen(palette().color(active ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
        p.drawText(rect.adjusted(rect.height() + offset, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, r.at(i).text);
    }
}

void combinationSelector::clicked(const QPoint &pos)
{
    const QList<row> r = rows();
    for(int i = 0; i < r.size(); i++)
    {
        if(r.at(i).combination >= 0 && rowRect(i).contains(pos))
        {
            tw->setActiveCombination(r.at(i).combination, !tw->isActiveCombination(r.at(i).combination));
            return;
        }
    }
}
