// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RESULTSPICTURE_H
#define RESULTSPICTURE_H

#include "pictureitem.h"
#include "structureview.h"

/* The results at the mouse in the tooltip of a viewport. A property with the pixmap would
 * not work: QML frees pixmaps much later, it does not know their size */
class resultsPicture : public pictureItem
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ResultsPicture)
    Q_PROPERTY(structureView *view MEMBER view REQUIRED)
public:
    explicit resultsPicture(QQuickItem *parent = nullptr) :
        pictureItem(parent) {}

protected:
    void componentComplete() override;

private:
    structureView *view = nullptr;
};

#endif // RESULTSPICTURE_H
