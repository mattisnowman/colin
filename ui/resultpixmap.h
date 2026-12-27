/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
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

#ifndef RESULTPIXMAP_H
#define RESULTPIXMAP_H

#include <QPixmap>
#include "structure.h"

// The results as a drawing with a table, in the font and the colors of w.
// The structure has to be calculated.
QPixmap nodeResults(const QWidget *w, const Structure *tw, const int &node);
QPixmap beamResults(const QWidget *w, const Structure *tw, const int &beam, const double &x);

#endif // RESULTPIXMAP_H
