// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "viewporttooltip.h"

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
    layout->setHorizontalSpacing(8);
    layout->setVerticalSpacing(4);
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
