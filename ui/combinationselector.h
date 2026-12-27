// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COMBINATIONSELECTOR_H
#define COMBINATIONSELECTOR_H

#include "selector.h"
#include "structure.h"

/* the box with the active combinations in the top left corner of the viewport,
 * all of them are listed under the mouse: a click shows or hides the results.
 * hidden as long as the file has no combinations */
class combinationSelector : public selector
{
    Q_OBJECT
public:
    explicit combinationSelector(Structure *tw, QWidget *parent = 0);

    void allowToShow(bool allow); // only one viewport has this box
    QSize sizeHint() const;

signals:
    void resized();

public slots:
    void actualize();

protected:
    void paintEvent(QPaintEvent *);
    void clicked(const QPoint &pos);

private:
    class row
    {
    public:
        row(const QString &t, const int &c) :
            text(t), combination(c) {}
        QString text;
        int combination; // -1: just a text
    };
    QList<row> rows() const;
    QRect rowRect(const int &i) const;

    Structure *tw;
    bool allowed;
};

#endif // COMBINATIONSELECTOR_H
