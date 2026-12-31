// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RESULTPIXMAP_H
#define RESULTPIXMAP_H

#include <QColor>
#include <QPixmap>
#include "structure.h"
#include "unitsettings.h"

// a part of the table with the results
struct resultBlock
{
    struct column
    {
        QString name;
        Unit unit;
        QColor color; // of the name, the one of the text if it is not valid
    };
    struct row
    {
        QString name;
        QStringList values; // one for each column
    };

    QList<column> columns;
    QList<row> rows;
};

// The structure has to be calculated. With several results there is a row
// with the smallest and one with the biggest values
QList<resultBlock> nodeTable(const Structure *tw, const int &node);
QList<resultBlock> beamTable(const QList<const Result *> &results, const int &beam, const double &x);

// The table with a drawing, in the font and the colors of the program
QPixmap nodeResults(const double &pixelRatio, const Structure *tw, const int &node);
QPixmap beamResults(const double &pixelRatio, const Structure *tw, const QList<const Result *> &results, const int &beam, const double &x);

#endif // RESULTPIXMAP_H
