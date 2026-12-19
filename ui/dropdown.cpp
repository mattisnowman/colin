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

#include "dropdown.h"

#include "abstractcolintooltip.h"
#include "selectorbox.h"

using selectorBox::offset;

panelButton::panelButton(const QIcon &icon, const QString &name, QWidget *parent) :
    QAbstractButton(parent),
    grayIfOff(false),
    marked(false)
{
    setIcon(icon);
    setText(name);
    setIconSize(QSize(32, 32));
    setFocusPolicy(Qt::NoFocus); // the panel handles the keys
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
}

void panelButton::setMarked(const bool &on)
{
    marked = on;
    update();
}

QSize panelButton::sizeHint() const
{
    return QSize(iconSpace() + fontMetrics().horizontalAdvance(text()) + 3 * offset,
                 qMax(iconSpace(), selectorBox::height(fontMetrics())));
}

void panelButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    const bool hover = isEnabled() && (marked || rect().contains(mapFromGlobal(QCursor::pos())));
    const bool gray = !isEnabled() || (grayIfOff && !isChecked());

    selectorBox::drawBox(&p, rect().adjusted(1, 1, -2, -2), palette(), isChecked() && isEnabled(), hover, isDown());

    QRect iconRect(QPoint(0, 0), iconSize());
    iconRect.moveCenter(QRect(0, 0, iconSpace(), height()).center());
    icon().paint(&p, iconRect, Qt::AlignCenter, gray ? QIcon::Disabled : QIcon::Normal);

    p.setPen(palette().color(gray ? QPalette::Disabled : QPalette::Active, QPalette::WindowText));
    p.drawText(rect().adjusted(iconSpace() + offset, 0, 0, 0), Qt::AlignLeft | Qt::AlignVCenter, text());
}

dropDown::dropDown(QWidget *parent) :
    QMenu(parent),
    marked(0)
{
    setAttribute(Qt::WA_TranslucentBackground); // round corners
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);

    box = new QVBoxLayout(this);
    box->setContentsMargins(2 * offset, 2 * offset, 2 * offset, 2 * offset);
    box->setSpacing(offset - 2); // the boxes are 1 px smaller than the buttons
    box->setSizeConstraint(QLayout::SetFixedSize);

    connect(this, SIGNAL(aboutToHide()),
                         this, SLOT(mark()));
}

void dropDown::addButton(QAction *a)
{
    panelButton *b = new panelButton(a->icon(), a->text(), this);
    b->setIconSize(QSize(16, 16));
    b->setCheckable(a->isCheckable());
    b->setChecked(a->isChecked());
    box->addWidget(b);
    connect(a, SIGNAL(toggled(bool)),
                      b, SLOT(setChecked(bool)));
    connect(b, SIGNAL(clicked()),
                      this, SLOT(hide()));
    connect(b, SIGNAL(clicked()),
                      a, SLOT(trigger()));
}

void dropDown::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    abstractColinToolTip::drawPanel(&p, rect(), palette());
}

// QMenu closes after every click that does not hit an action
void dropDown::mousePressEvent(QMouseEvent *e)
{
    if(!rect().contains(e->pos()))
        QMenu::mousePressEvent(e);
}

void dropDown::mouseReleaseEvent(QMouseEvent *e)
{
    if(!rect().contains(e->pos()))
        QMenu::mouseReleaseEvent(e);
}

void dropDown::keyPressEvent(QKeyEvent *e)
{
    QList<panelButton *> buttons;
    for(panelButton *b : findChildren<panelButton *>())
        if(b->isEnabled())
            buttons.append(b);
    const int i = buttons.indexOf(marked); // -1 if there is none

    if(e->key() == Qt::Key_Down && !buttons.isEmpty())
        mark(buttons.at((i + 1) % buttons.size()));
    else if(e->key() == Qt::Key_Up && !buttons.isEmpty())
        mark(buttons.at(i > 0 ? i - 1 : buttons.size() - 1));
    else if(i >= 0 && (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter || e->key() == Qt::Key_Space))
        marked->click();
    else
        QMenu::keyPressEvent(e);
}

void dropDown::mark(panelButton *b)
{
    if(marked)
        marked->setMarked(false);
    marked = b;
    if(marked)
        marked->setMarked(true);
}
