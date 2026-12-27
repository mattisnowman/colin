/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#ifndef NEWSLABEL_H
#define NEWSLABEL_H

#include <QTimer>

#include "abstractcolintooltip.h"

/* News of the program in the lower right corner of the drawing, e.g. mistakes in the
 * structure or in the cross section. Only visible if there are any, a click closes it
 * until they change */
class newsLabel : public QLabel
{
    Q_OBJECT
public:
    explicit newsLabel(QWidget *drawing) :
        QLabel(drawing)
    {
        setWordWrap(true);
        setMargin(10);
        setCursor(Qt::ArrowCursor);
        hide();
        drawing->installEventFilter(this);
    }

    void setNews(const QStringList &n)
    {
        if(n == news)
            return;
        news = n;
        if(news.isEmpty())
            hide();
        else
            showNews(tr("warnings"));
    }

    // the title alone disappears after a while
    void showNews(const QString &title)
    {
        setText((QStringList("<b>" + title + "</b>") + news).join("<br>"));
        place();
        show();
        QTimer::singleShot(4000, this, [this]
                           {
                               if(news.isEmpty())
                                   hide(); });
    }

protected:
    bool eventFilter(QObject *obj, QEvent *event)
    {
        if(event->type() == QEvent::Resize)
            place();
        return QLabel::eventFilter(obj, event);
    }

    void paintEvent(QPaintEvent *e)
    {
        QPainter p(this);
        abstractColinToolTip::drawPanel(&p, rect(), palette());
        p.end();

        QLabel::paintEvent(e);
    }

    void mousePressEvent(QMouseEvent *) {} // not for the drawing
    void mouseReleaseEvent(QMouseEvent *) { hide(); }

private:
    void place()
    {
        const int distance = 10; // to the border
        const int w = qMin(330, parentWidget()->width() - 2 * distance), h = heightForWidth(w);
        setGeometry(parentWidget()->width() - w - distance, parentWidget()->height() - h - distance, w, h);
    }

    QStringList news;
};

#endif // NEWSLABEL_H
