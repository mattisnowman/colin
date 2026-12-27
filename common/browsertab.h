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
