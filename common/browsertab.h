// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef BROWSERTAB_H
#define BROWSERTAB_H

#include <emscripten/html5.h>

#include "program.h"

/* Only for the browser: a tab that is closed does not close the window */
inline void watchTab(program *p)
{
    emscripten_set_beforeunload_callback(p, [](int, const void *, void *p) -> const char *
                                         {
        static_cast<program *>(p)->saveSettings();
        // Firefox could stop a second save halfway, that would destroy the settings
        emscripten_set_visibilitychange_callback(nullptr, false, nullptr);
        return static_cast<program *>(p)->changedFiles().isEmpty() ? nullptr : "unsaved"; }); // the browser asks with its own text
    // often the last sign on a phone
    emscripten_set_visibilitychange_callback(p, false, [](int, const EmscriptenVisibilityChangeEvent *e, void *p)
                                             {
        if(e->hidden)
            static_cast<program *>(p)->saveSettings();
        return false; });
    QObject::connect(p, &QObject::destroyed, emscripten_html5_remove_all_event_listeners);
}

#endif // BROWSERTAB_H
