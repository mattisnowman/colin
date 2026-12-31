// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "support.h"

Support::Support()
{
}

Support::Support(Colin::Action a)
{
    if((a & Colin::DrawSupportH) == Colin::DrawSupportH)
        b |= Support::X;
    if((a & Colin::DrawSupportV) == Colin::DrawSupportV)
        b |= Support::Z;
    if((a & Colin::DrawSupportM) == Colin::DrawSupportM)
        b |= Support::Phi;
}
