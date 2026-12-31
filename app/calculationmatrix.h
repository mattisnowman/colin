// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATIONMATRIX_H
#define CALCULATIONMATRIX_H

#include <functional>

#include "calculationmarks.h"

/* A matrix of the calculation page, and where its elements are in the structure */
struct matrix
{
    struct line // a row or a column
    {
        QString name;
        QList<Dof> dofs; // where it is in the structure
        bool marked = false;
        bool locked = false;
        bool force = false; // and not a displacement
    };
    QList<line> rows;
    QList<line> columns;
    std::function<double(int, int)> value;
    std::function<QString(int, int)> explanation = {};
    std::function<QList<int>(int, int)> beams = {};   // that the element comes from
    std::function<const Dof *(int, int)> dof = {};    // of the element, instead of the ones of its row and column
    std::function<QString(int, int)> text = {};       // instead of the value, a|b is a fraction
    int exponent = 0;                                 // of the factor behind the matrix
    std::function<bool(int, int)> lockedElement = {}; // if it is not the whole row or column
    int textLines = 1;                                // fractions need 2
    bool vectors = false;                             // every column has its own brackets
    bool equation = false;                            // and the first one = the second one
    bool stiffness = false;                           // the forces if the displacement of the column is 1
};

#endif // CALCULATIONMATRIX_H
