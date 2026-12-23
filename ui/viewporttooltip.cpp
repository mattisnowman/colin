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

#include "viewporttooltip.h"

#include <QScreen>

viewPortToolTip::viewPortToolTip(QWidget *parent) :
    abstractColinToolTip(parent)
{
    QGridLayout *layout = new QGridLayout(this);
    icon_ = new QLabel(this);
    text_ = new QLabel(this);
    extend_ = new QLabel(this);
    results_ = new QLabel(this);
    icon_->setFixedSize(24, 24);
    layout->addWidget(icon_, 0, 0, 1, 1);
    layout->addWidget(text_, 0, 1, 1, 1);
    layout->addWidget(extend_, 1, 0, 1, 2);
    layout->addWidget(results_, 2, 0, 1, 2);
    layout->setColumnStretch(1, 1);
    layout->setContentsMargins(10, 8, 10, 8);
    layout->setSpacing(8);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
}

void viewPortToolTip::set(const QIcon &i, const QString &s, const QString &more, const QPixmap &results)
{
    if(i.isNull())
        icon_->hide();
    else
    {
        icon_->show();
        icon_->setPixmap(i.pixmap(icon_->size(), QIcon::Normal, QIcon::Off));
    }
    if(more.isEmpty())
        extend_->hide();
    else
    {
        extend_->show();
        extend_->setText(more);
    }
    results_->setPixmap(results);
    results_->setHidden(results.isNull());
    text_->setText(s);
    resize(sizeHint());
    place();
    if(this->isHidden())
        this->show();
}

// next to the mouse, on the other side of it if there is no room on the screen
void viewPortToolTip::place()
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

bool viewPortToolTip::allowed() const
{
    // visible over the viewport itself, hidden over its buttons and outside.
    // The cursor position alone is not enough, another window can cover the viewport
    const QWidget *view = parentWidget();
    return abstractColinToolTip::allowed() && view->underMouse() &&
           !view->childAt(view->mapFromGlobal(QCursor::pos()));
}

bool viewPortToolTip::eventFilter(QObject *obj, QEvent *event)
{
    if(obj != parent() && obj->parent() != parent())
        return abstractColinToolTip::eventFilter(obj, event);

    if(event->type() == QEvent::Enter || event->type() == QEvent::Leave)
    {
        // only toggle on a real change: Qt 6 resends Enter whenever a window
        // appears or disappears under the mouse, so toggling on every
        // Enter/Leave never ends.
        const bool wanted = allowed();
        if(wanted != isVisible())
            setVisible(wanted);
        return abstractColinToolTip::eventFilter(obj, event);
    }

    if(obj == parent() && event->type() == QEvent::MouseMove)
    {
        place();
    }
    return abstractColinToolTip::eventFilter(obj, event);
}
