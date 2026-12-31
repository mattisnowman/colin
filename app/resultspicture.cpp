// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "resultspicture.h"

#include <QQuickWindow>

void resultsPicture::componentComplete()
{
    pictureItem::componentComplete();
    connect(view, &structureView::mouseChanged, this, [this]
            {
                if(window()) // none while its tab is closed
                    setPixmap(view->resultsAtMouse(window()->effectiveDevicePixelRatio())); });
}
