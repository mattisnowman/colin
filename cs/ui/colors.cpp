// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "colors.h"

QColor colors::area(int i) const
{
    static const QRgb areas[] = {0x3d6fb6, 0x3a9d7c, 0x8a63b8, 0xb8902f, 0xc45c7c, 0x4a9fb8, 0x7d8f3a, 0xa0674b};
    const QColor c(areas[i % std::size(areas)]);
    return background.lightness() < 128 ? c.lighter(140) : c;
}

colorSettings &colors::settings()
{
    static colorSettings all({{"background", QObject::tr("background"), 0xf5f6f8, 0x222428},
                              {"grid", QObject::tr("grid"), 0xdce0e6, 0x383c43},
                              {"ink", QObject::tr("holes and centre"), 0x23272e, 0xebebeb},
                              {"mistake", QObject::tr("mistakes"), 0xe0483e, 0xff5a5a},
                              {"reference", QObject::tr("mirror images and principal axes"), 0x9aa1ad, 0x7b828d},
                              {"selection", QObject::tr("selection"), 0x1e88e5, 0x4aa8ff}});
    return all;
}

colors colors::current()
{
    const bool dark = appearance::isDark();
    const colorSettings &s = settings(); // in the order of the list above
    return {s.color(0, dark), s.color(1, dark), s.color(2, dark), s.color(3, dark), s.color(4, dark), s.color(5, dark)};
}
