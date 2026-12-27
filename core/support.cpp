// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "support.h"

Support::Support()
{
}

Support::Support(Colin::Action a)
{
    if((a & Colin::drawSupportH) == Colin::drawSupportH)
        b |= Support::X;
    if((a & Colin::drawSupportV) == Colin::drawSupportV)
        b |= Support::Z;
    if((a & Colin::drawSupportM) == Colin::drawSupportM)
        b |= Support::Phi;
}
