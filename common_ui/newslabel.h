// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef NEWSLABEL_H
#define NEWSLABEL_H

#include <QTimer>

#include "abstractcolintooltip.h"
#include "drawing.h"
#include "svgicons.h"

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
        pause.setSingleShot(true);
        connect(&pause, &QTimer::timeout, this, [this]
                {
                    if(news.isEmpty())
                        hide(); });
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

    // the title alone has no icon and disappears after a while
    void showNews(const QString &title, const QString &iconName = "warning")
    {
        icon = news.isEmpty() ? QString() : iconName;
        setContentsMargins(icon.isEmpty() ? 0 : svgIcons::iconSize().width() + margin(), 0, 0, 0);
        setText((QStringList("<b>" + title + "</b>") + news).join("<br>"));
        place();
        show();
        pause.start(4000);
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
        if(icon == "error")
        {
            QPalette tint = palette();
            tint.setColor(QPalette::Window, faded(QColor(224, 72, 62), 35));
            abstractColinToolTip::drawPanel(&p, rect(), tint);
        }
        if(!icon.isEmpty())
            svgIcons::svgIcon(icon).paint(&p, margin(), 0, svgIcons::iconSize().width(), height());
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
    QString icon;
    QTimer pause; // until the title disappears
};

#endif // NEWSLABEL_H
