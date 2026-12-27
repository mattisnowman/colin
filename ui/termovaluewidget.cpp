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

#include "termovaluewidget.h"

termoValueWidget *termoValueWidget::instance_ = NULL;

termoValueWidget::termoValueWidget(QWidget *parent) :
    QWidget(parent)
{
    instance_ = this;
    setMouseTracking(true);
    setFixedSize(100, 120);
    setAttribute(Qt::WA_TranslucentBackground, true);
    form = 1;
    formBut = new QPushButton(colinIcons::instance().icon(wgv_load::tempChange), "", this);
    formBut->setIconSize(QSize(32, 32));
    formBut->setFixedSize(QSize(50, 50));
    formBut->move(100 - 50, 120 - 50);
    formBut->installEventFilter(this);
    value = 20;
    min = -40;
    max = 40;
    mousePressed = false;
    setFocusPolicy(Qt::WheelFocus);
    setFocus();

    setCursor(Qt::ArrowCursor);

    connect(formBut, SIGNAL(clicked()),
                            this, SLOT(typChanged()));
}
termoValueWidget::~termoValueWidget()
{
    if(instance_ == this)
        instance_ = NULL;
}

void termoValueWidget::finish()
{
    if(!instance_)
        return;
    termoValueWidget *termo = instance_;
    instance_ = NULL;
    emit termo->chosen(termo->value, termo->form);
    termo->deleteLater();
}

void termoValueWidget::typChanged()
{
    if(form == 1)
    {
        form = 2;
        formBut->setIcon(colinIcons::instance().icon(wgv_load::tempDiffrence));
    }
    else
    {
        form = 1;
        formBut->setIcon(colinIcons::instance().icon(wgv_load::tempChange));
    }
}

void termoValueWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    double dMin = min;
    double dMax = max;
    structPainter::drawThermometer(&p, QRect(0, 0, 50, 120), value, viewPortSettings::instance().ink(), hasFocus(), &dMax, &dMin);
    minP = dMin;
    maxP = dMax;
}

void termoValueWidget::mousePressEvent(QMouseEvent *e)
{
    mousePressed = true;
    mouseMoveEvent(e);
}

// whole degrees, the tens attract the value
static double snapped(const double &value)
{
    const double ten = 10 * qRound(value / 10);
    return fabs(value - ten) < 2 ? ten : static_cast<int>(value);
}

void termoValueWidget::mouseMoveEvent(QMouseEvent *e)
{
    if(!mousePressed)
        return;

    const double y = qBound(maxP, e->position().y(), minP);
    value = snapped(max - (y - maxP) * (max - min) / (minP - maxP));
    repaint();
}

void termoValueWidget::mouseReleaseEvent(QMouseEvent *)
{
    mousePressed = false;

    adjustLimites();
    repaint();
}

void termoValueWidget::changeValue(const double &step)
{
    value = snapped(value + step);
    adjustLimites();
    repaint();
}

void termoValueWidget::wheelEvent(QWheelEvent *e)
{
    changeValue(e->angleDelta().y() > 0 ? 10 : -10);
}

void termoValueWidget::adjustLimites()
{
    max = qMax(value > 0 ? value * 2 : -value / 2, 10.);
    min = qMin(value > 0 ? -value / 2 : value * 2, -10.);
}

void termoValueWidget::keyPressEvent(QKeyEvent *e)
{
    switch(e->key())
    {
    case Qt::Key_Up:
        changeValue(10);
        break;
    case Qt::Key_Down:
        changeValue(-10);
        break;
    case Qt::Key_Left:
    case Qt::Key_Right:
        typChanged();
        break;
    case Qt::Key_Enter:
    case Qt::Key_Backspace:
    case Qt::Key_Return:
        finish();
        break;
    case Qt::Key_Escape:
        deleteLater();
        break;
    default:
        e->ignore();
    }
}
