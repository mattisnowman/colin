// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "icons.h"

QImage iconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QImage img = svgIcons::image(id.section('/', 1), qMax(1, requestedSize.width()), id.startsWith("dark"), id.section('/', 0, 0).endsWith("off"));
    *size = img.size();
    return img;
}

icons *icons::create(QQmlEngine *engine, QJSEngine *)
{
    engine->addImageProvider("icons", new iconProvider);
    return new icons;
}
