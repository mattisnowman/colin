// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RESULTPIXMAP_H
#define RESULTPIXMAP_H

#include <QPixmap>
#include "structure.h"

// The results as a drawing with a table, in the font and the colors of w.
// The structure has to be calculated.
QPixmap nodeResults(const QWidget *w, const Structure *tw, const int &node);
QPixmap beamResults(const QWidget *w, const Structure *tw, const int &beam, const double &x);

#endif // RESULTPIXMAP_H
