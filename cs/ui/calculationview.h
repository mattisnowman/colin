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

#ifndef CALCULATIONVIEW_H
#define CALCULATIONVIEW_H

#include <QTextBlock>
#include <QTextBrowser>

#include "document.h"
#include "unit.h"

/* All steps of the calculation on squared paper, like in Colin. Only written while it is visible */
class calculationView : public QTextBrowser
{
    Q_OBJECT
public:
    explicit calculationView(::document *doc, QWidget *parent = nullptr);
    void setUnit(const unit &u);

signals:
    void shown(bool on);

protected:
    void paintEvent(QPaintEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *e) override;
    void showEvent(QShowEvent *e) override;
    void hideEvent(QHideEvent *e) override;

private:
    // of the tables, each one belongs to a part
    struct row
    {
        int part;
        QTextBlock first, last;
    };

    void refresh();
    void findRows();
    QRectF rectOf(const row &r) const; // in the viewport
    void showSelection();
    void choosePart();

    ::document *doc;
    unit lengthUnit;
    QList<row> rows;
    int partShown = 0; // the part with its formulas
};

#endif // CALCULATIONVIEW_H
