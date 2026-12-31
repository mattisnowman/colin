// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLINICONS_H
#define COLINICONS_H

#include <QString>

#include "colin_namespace.h"
#include "svgicons.h"
#include "support.h"
#include "catcher.h"
#include "load.h"

/* The names of the icons, see svgicons.h */
class colinIcons
{
public:
    static QString icon(const Colin::Action &a);
    static QString icon(const catcher::CatchCases &c);
    static QString icon(const Load::form &f);
    static QString icon(const Support::supports &b);

    static QString icon(const catcher::CatchCase &c) { return icon(catcher::CatchCases(c)); }

    static QString setsIcon(bool combination, bool add = false); // of load sets
};

#endif // COLINICONS_H
