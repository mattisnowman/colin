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
    void showEvent(QShowEvent *e) override;
    void hideEvent(QHideEvent *e) override;

private:
    void refresh();
    void showSelection();

    ::document *doc;
    unit lengthUnit;
};

#endif // CALCULATIONVIEW_H
