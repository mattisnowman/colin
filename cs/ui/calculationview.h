// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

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
