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

#include <QEvent>
#include <QLabel>
#include <QPainter>
#include <QScreen>

class abstractColinToolTip : public QLabel
{
public:
    abstractColinToolTip(QWidget *parent = 0) :
        QLabel(parent)
    {
        // the mouse must never hit the tooltip, only what is below it
        setWindowFlags(Qt::ToolTip | Qt::WindowTransparentForInput |
                       Qt::FramelessWindowHint); // the browser has a gray background without it

        setAttribute(Qt::WA_TranslucentBackground); // round corners

        if(parent)
            parent->installEventFilter(this);
    }

    void setVisible(bool visible)
    {
        QLabel::setVisible(visible && allowed());
    }

    // next to the mouse, on the other side of it if there is no room on the screen
    void place()
    {
        const QPoint distance(30, 30);
        const QRect screen = parentWidget()->screen()->availableGeometry();
        const QPoint mouse = QCursor::pos();
        QPoint corner = mouse + distance;
        if(corner.x() + width() > screen.right())
            corner.setX(mouse.x() - distance.x() - width());
        if(corner.y() + height() > screen.bottom())
            corner.setY(mouse.y() - distance.y() - height());
        move(corner);
    }

    // the look of all tooltips, also for those that are just painted.
    // uses the colors of a normal window to follow the light and dark mode
    static void drawPanel(QPainter *p, const QRect &rect, const QPalette &palette)
    {
        QColor border = palette.color(QPalette::WindowText);
        border.setAlpha(60);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(border);
        p->setBrush(palette.color(QPalette::Window));
        p->drawRoundedRect(QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
        p->restore();
    }

    void paintEvent(QPaintEvent *e)
    {
        QPainter p(this);
        drawPanel(&p, rect(), palette());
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
