/***********************************************************
 * Colin
 *
 * Copyright (C) 2026 Matthias Rauter (matthias@rauter.it)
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

#include "colors.h"

#include "appearance.h"

QColor colors::area(int i) const
{
    static const QRgb areas[] = {0x3d6fb6, 0x3a9d7c, 0x8a63b8, 0xb8902f, 0xc45c7c, 0x4a9fb8, 0x7d8f3a, 0xa0674b};
    const QColor c(areas[i % std::size(areas)]);
    return background.lightness() < 128 ? c.lighter(140) : c;
}

const colors &colors::light()
{
    static const colors c = {0xf5f6f8, 0xdce0e6, 0x23272e, 0xe0483e, 0x9aa1ad, 0xff9500};
    return c;
}

const colors &colors::dark()
{
    static const colors c = {0x222428, 0x383c43, 0xebebeb, 0xff5a5a, 0x7b828d, 0xffaa00};
    return c;
}

const colors &colors::current()
{
    return appearance::isDark() ? dark() : light();
}
