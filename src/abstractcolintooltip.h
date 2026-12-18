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

#include <QLabel>
#include <QStylePainter>
#include <QStyleOptionFrame>
#include <QToolTip>

class abstractColinToolTip : public QLabel
{
public:
    abstractColinToolTip(QWidget *parent = 0) :
        QLabel(parent)
    {
        // the mouse must never hit the tooltip, only what is below it
        setWindowFlags(Qt::ToolTip | Qt::WindowTransparentForInput);

        setForegroundRole(QPalette::ToolTipText);
        setBackgroundRole(QPalette::ToolTipBase);
        setPalette(QToolTip::palette());
        ensurePolished();
        setFrameStyle(QFrame::NoFrame);
        setWindowOpacity(style()->styleHint(QStyle::SH_ToolTipLabel_Opacity, 0, this) / 255.);

        if(parent)
            parent->installEventFilter(this);
    }

    void setVisible(bool visible)
    {
        QLabel::setVisible(visible && allowed());
    }

    void paintEvent(QPaintEvent *e)
    {
        QStylePainter p(this);
        QStyleOptionFrame opt;
        opt.initFrom(this);
        p.drawPrimitive(QStyle::PE_PanelTipLabel, opt);
        p.end();

        QLabel::paintEvent(e);
    }

    QSize sizeHint() const
    {
        return QWidget::sizeHint();
    }

protected:
    // false if the tooltip must not be visible, even if somebody calls show()
    virtual bool allowed() const
    {
        return !parentWidget() || parentWidget()->isActiveWindow();
    }

    // the tooltip is a window of its own, it does not disappear with its parent
    bool eventFilter(QObject *obj, QEvent *event)
    {
        if(obj == parent() && (event->type() == QEvent::WindowDeactivate || event->type() == QEvent::Hide))
            hide();
        return QLabel::eventFilter(obj, event);
    }
};

#endif // ABSTRACTCOLINTOOLTIP_H
