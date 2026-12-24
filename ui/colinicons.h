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

#ifndef COLINICONS_H
#define COLINICONS_H

#include <QIcon>
#include <QLabel>
#include <QPainter>

#include "colin_namespace.h"
#include "svgicons.h"
#include "wgv_bearing.h"
#include "viewportsettings.h"
#include "catcher.h"
#include "wgv_load.h"

class colinIcons : public svgIcons
{
public:
    static colinIcons &instance()
    {
        if(!instance_)
            instance_ = new colinIcons();
        return *instance_;
    }

    QIcon icon(const Colin::Action &a) const;
    QIcon icon(const catcher::CatchCases &c) const;
    QIcon icon(const Colin::otherAction &a) const;
    QIcon icon(const wgv_load::form &f) const;
    QIcon icon(const wgv_bearing::bearings &b) const;
    QIcon icon(const Colin::Color &c) const;

    inline QIcon icon(const catcher::CatchCase &c) const { return icon(catcher::CatchCases(c)); }

private:
    colinIcons() {}

    static colinIcons *instance_;
};

#endif // COLINICONS_H
