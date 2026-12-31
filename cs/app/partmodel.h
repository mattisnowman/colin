// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PARTMODEL_H
#define PARTMODEL_H

#include "editedsection.h"
#include "objectmodel.h"

/* The rows of the tree: all parts and their dimensions in one list for each shape */
class partModel : public objectModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(PartModel)
    QML_UNCREATABLE("")
public:
    explicit partModel(editedSection *edited);

    Q_INVOKABLE bool isPoint(int row) const; // of a polygon, and not the one to add
    Q_INVOKABLE void insertPoint(int row);   // behind it
    Q_INVOKABLE void deletePoint(int row);

protected:
    QColor selectionColor() const override;
    bool isSelected(const row &r) const override { return r.part < 0 && edited->selection().contains(r.object); }
    void setSelection(const QList<row> &selected) override;

private:
    class partList;

    void change(int i, const part &p, const QString &text) const; // if it is valid

    editedSection *edited;
};

#endif // PARTMODEL_H
