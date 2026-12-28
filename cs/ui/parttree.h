// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PARTTREE_H
#define PARTTREE_H

#include "document.h"
#include "objecttree.h"
#include "unit.h"

/* All parts and their dimensions in one list for each shape */
class partTree : public objectTree
{
    Q_OBJECT
public:
    explicit partTree(document *doc, QWidget *parent = nullptr);
    void setUnit(const unit &u);

protected:
    void contextMenuEvent(QContextMenuEvent *e) override;
    QColor selectionColor() const override;

private:
    class partRow;

    void refresh();
    void showSelection();
    QList<int> selectedParts() const;
    void change(int i, const part &p, const QString &text) const; // if it is valid

    document *doc;
    unit lengthUnit;
};

#endif // PARTTREE_H
