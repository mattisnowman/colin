// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include <QPointF>
#include <QStringList>
#include <optional>

class Structure;

namespace clipboard
{
    void copy(const Structure &tw, const std::optional<QPointF> &base = {}); // the selection
    QStringList paste();                                                     // with the next click in a viewport, returns the news
    Structure *toPaste();                                                    // until then
    void clear();                                                            // nothing waits for a click
} // namespace clipboard

#endif // CLIPBOARD_H
