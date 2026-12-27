// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLINICONS_H
#define COLINICONS_H

#include <QIcon>
#include <QLabel>
#include <QPainter>

#include "colin_namespace.h"
#include "svgicons.h"
#include "support.h"
#include "viewportsettings.h"
#include "catcher.h"
#include "load.h"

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
    QIcon icon(const Load::form &f) const;
    QIcon icon(const Support::supports &b) const;
    QIcon icon(const Colin::Color &c) const;

    inline QIcon icon(const catcher::CatchCase &c) const { return icon(catcher::CatchCases(c)); }

private:
    colinIcons() {}

    static colinIcons *instance_;
};

#endif // COLINICONS_H
