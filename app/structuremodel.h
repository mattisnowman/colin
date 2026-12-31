// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STRUCTUREMODEL_H
#define STRUCTUREMODEL_H

#include "objectmodel.h"
#include "structure.h"

/* The rows of the tree with all objects of the structure. The lists are in objectlists.h */
class structureModel : public objectModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(StructureModel)
    QML_UNCREATABLE("")
    Q_PROPERTY(bool isVisible MEMBER isVisible)
public:
    enum list
    {
        Nothing = -1,
        Nodes,
        Beams,
        Forces,
        Temperatures,
        Displacements,
        LoadSets,
        Combinations
    };
    Q_ENUM(list)

    explicit structureModel(Structure *tw);

    Q_INVOKABLE treeRow place(int row) const; // the object is -1 if it does not exist

    // the selection of the drawing, and the rows that are only selected here if somebody sees them
    void deleteSelection();

protected:
    QColor selectionColor() const override;
    bool isSelected(const row &r) const override;
    void setSelection(const QList<row> &selected) override;

private:
    typedef void (Structure::*numberSignal)(const int &);
    void addObjects(objectList *objects, numberSignal added, numberSignal changed, numberSignal erased);
    bool isDrawn(const row &r) const; // or it is only in the tree, like the load sets

    Structure *tw;
    bool isVisible = false;
    QList<row> others; // selected rows that are not drawn
};

#endif // STRUCTUREMODEL_H
