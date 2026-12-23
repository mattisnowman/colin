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

#include "viewportpresenter.h"
#include "viewportsettings.h"

viewPortPresenter::viewPortPresenter(QWidget *parent) :
    QWidget(parent)
{
    setMouseTracking(true);

    mouseRect = QRect(-1, -1, 0, 0);

    connect(&viewPortSettings::instance(), SIGNAL(settingschanged()),
                                                  this, SLOT(repaint()));
}

void viewPortPresenter::paintEvent(QPaintEvent *)
{
    QPainter p(this);

    const int rw = width() / central->rowmax();

    QColor cg1 = palette().color(QPalette::Light);
    QColor cg2 = palette().color(QPalette::Dark);
    QRadialGradient grad(rw / 2, -rw / 4, rw * 5 / 4);
    grad.setColorAt(0, cg1);
    grad.setColorAt(1, cg2);

    p.setBrush(QBrush(grad));

    QRadialGradient grad2(grad);
    grad2.setColorAt(0, cg1.lighter(130));
    grad2.setColorAt(1, cg2.lighter(130));

    QStyleOptionMenuItem opt;
    opt.initFrom(this);
    opt.state = QStyle::State_Enabled |
                QStyle::State_MouseOver |
                QStyle::State_Active |
                QStyle::State_Selected;
    opt.rect = QRect(0, 0, rw - 1, rw - 1);

    QFont f = font();
    f.setPointSize(f.pointSize() * 2);
    p.setFont(f);
    for(int i = 0; i < central->viewCount(); i++)
    {
        const QRect box(7, 7, rw - 14, rw - 14);
        p.save();
        p.translate(field(i).topLeft() - box.topLeft());
        if(field(i).intersects(mouseRect))
            style()->drawControl(QStyle::CE_MenuItem, &opt, &p, this);
        p.setBrush(QBrush(central->isVisible(i) ? grad : grad2));
        p.drawRect(box);

        QList<Colin::resultInfo> results;
        for(const Colin::resultInfo &r : Colin::results)
            if(viewPortSettings::instance().elements(i).testFlag(r.element))
                results.append(r);
        for(int j = 0; j < results.size(); j++)
        {
            const int w = (rw - 14 - 4) / results.size();
            p.setPen(viewPortSettings::instance().color(results.at(j).color));
            p.drawText(QRectF(7 + j * w, rw / 2 - f.pointSize() - 2, w, f.pointSize() + 4), Qt::AlignCenter, results.at(j).name);
        }
        p.restore();
    }

    QLinearGradient gradm(mouseRect.topLeft(), mouseRect.bottomRight());
    gradm.setColorAt(0, QColor(255, 138, 0, 100));
    gradm.setColorAt(1, QColor(120, 52, 75, 100));
    p.setPen(QColor(255, 138, 0));
    p.setBrush(QBrush(gradm));
    p.drawRect(mouseRect);
}

// the square of a viewport
QRect viewPortPresenter::field(const int &i) const
{
    const int rowmax = central->rowmax();
    const int rw = width() / rowmax;
    return QRect(i % rowmax * rw + 7, i / rowmax * rw + 7, rw - 14, rw - 14);
}

void viewPortPresenter::mousePressEvent(QMouseEvent *e)
{
    mouseRect = QRect(e->pos().x() - 1, e->pos().y() - 1, 1, 1);
}

void viewPortPresenter::mouseMoveEvent(QMouseEvent *e)
{
    if(mouseRect.x() < 0)
        return;

    mouseRect = QRect(mouseRect.x(), mouseRect.y(),
                      e->pos().x() - mouseRect.x(),
                      e->pos().y() - mouseRect.y());
    repaint();
}

void viewPortPresenter::mouseReleaseEvent(QMouseEvent *)
{
    if(mouseRect.x() < 0) // the button was pressed somewhere else
        return;

    QList<int> visible;
    for(int i = 0; i < central->viewCount(); i++)
        if(field(i).intersects(mouseRect))
            visible.append(i);
    central->setVisibleViews(visible);
    mouseRect = QRect(-1, -1, 0, 0);
    emit picked();
}
