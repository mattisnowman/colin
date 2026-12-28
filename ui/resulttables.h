// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef RESULTTABLES_H
#define RESULTTABLES_H

class QMimeData;
class Structure;

/* The results of the active combinations as tables, to paste them into a
 * spreadsheet or a document: reactions, internal forces and displacements. */
QMimeData *resultTables(const Structure &tw);

#endif // RESULTTABLES_H
