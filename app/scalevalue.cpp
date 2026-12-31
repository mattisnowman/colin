// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "scalevalue.h"

void scaleValue::setFile(colinFile *f)
{
    file_ = f;
    connect(tw(), &Structure::changedScale, this, &scaleValue::changed);
}

void scaleValue::multiply(double factor)
{
    (tw()->*what().setValue)(value() * factor);
    if(value() > end * 0.8)
        setRange();
}

void scaleValue::fit()
{
    what().fit(tw());
    setRange();
}

void scaleValue::setRange()
{
    if(value() > 0)
        end = 2 * value();
    emit changed();
}
