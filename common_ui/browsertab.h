// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef BROWSERTAB_H
#define BROWSERTAB_H

#include <QObject>

#include <emscripten/html5.h>

/* Only for the browser: a tab that is closed sends no closeEvent */
template <class Window>
void watchTab(Window *w)
{
    emscripten_set_beforeunload_callback(w, [](int, const void *, void *w) -> const char *
                                         {
        static_cast<Window *>(w)->saveSettings();
        // Firefox could stop a second save halfway, that would destroy the settings
        emscripten_set_visibilitychange_callback(nullptr, false, nullptr);
        return static_cast<Window *>(w)->hasUnsavedFiles() ? "unsaved" : nullptr; }); // the browser asks with its own text
    // often the last sign on a phone
    emscripten_set_visibilitychange_callback(w, false, [](int, const EmscriptenVisibilityChangeEvent *e, void *w)
                                             {
        if(e->hidden)
            static_cast<Window *>(w)->saveSettings();
        return false; });
    QObject::connect(w, &QObject::destroyed, emscripten_html5_remove_all_event_listeners);
}

#endif // BROWSERTAB_H
