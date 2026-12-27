// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colinversion.h"

const char *ColinVersion()
{
    return "__VERSION__"; // placeholder, the build does not replace it
                          // format: major.minor.bugfix.translation
}

const char *BuildDate()
{
    return "__BUILD_DATE__";
}
