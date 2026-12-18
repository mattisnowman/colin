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

#ifndef ABSTRACTCOLINTOOLTIP_H
#define ABSTRACTCOLINTOOLTIP_H

#include <QtGui/QLabel>
#include <QtGui/QStylePainter>
#include <QtGui/QStyleOptionFrame>
#include <QtGui/QToolTip>

class abstractColinToolTip : public QLabel
{
public:
    abstractColinToolTip(QWidget *parent = 0) :
        QLabel(parent)
    {
        setWindowFlags(Qt::ToolTip);

        setForegroundRole(QPalette::ToolTipText);
        setBackgroundRole(QPalette::ToolTipBase);
        setPalette(QToolTip::palette());
        ensurePolished();
        setFrameStyle(QFrame::NoFrame);
        setWindowOpacity(style()->styleHint(QStyle::SH_ToolTipLabel_Opacity, 0, this) / 255.);
    }

    void paintEvent(QPaintEvent *e)
    {
        QStylePainter p(this);
        QStyleOptionFrame opt;
        opt.init(this);
        p.drawPrimitive(QStyle::PE_PanelTipLabel, opt);
        p.end();

        QLabel::paintEvent(e);
    }

    QSize sizeHint() const
    {
        return QWidget::sizeHint();
    }
};

#endif // ABSTRACTCOLINTOOLTIP_H
