// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef OPENCELL_H
#define OPENCELL_H

#include <QAbstractItemView>
#include <QApplication>

/* An open cell of a tree or a list writes its value when it loses the focus, but shortcuts
 * and buttons do not take it. To be called before the program uses the values */
inline void writeOpenCell()
{
    const QWidget *editor = QApplication::focusWidget();
    const QWidget *cells = editor ? editor->parentWidget() : nullptr;
    if(QAbstractItemView *view = cells ? qobject_cast<QAbstractItemView *>(cells->parentWidget()) : nullptr)
        view->setFocus();
}

#endif // OPENCELL_H
