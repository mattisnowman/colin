// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef EDITEDSECTION_H
#define EDITEDSECTION_H

#include <QObject>
#include <QUndoStack>

#include "section.h"

/* The cross section of a file and what is selected in it. Every change can be undone */
class editedSection : public QObject
{
    Q_OBJECT
public:
    explicit editedSection(QUndoStack *undo) :
        undo(undo) {}
    const section &current() const { return section_; }
    void change(const section &s, const QString &text, QList<int> selection = {}); // can be undone
    void add(const QList<part> &parts, const QString &text);                       // and select them

    const QList<int> &selection() const { return selection_; } // sorted
    void select(QList<int> parts);
    int hovered() const { return hovered_; } // the part below the mouse in any view, or -1
    void hover(int i);

    void deleteSelection();
    void switchHoles();                   // the selected areas become holes and the other way round
    void rotateSelection(double degrees); // about its centre, counter-clockwise
    QByteArray selectionToText() const;
    bool paste(const QByteArray &text); // next to what is there already

    QByteArray toText() const; // for the file
    bool read(const QByteArray &text);
    // to paste the cross section into the library of Colin
    QString forColin(const QString &name) const;

signals:
    void changed(); // the selection might be different too
    void selectionChanged();
    void hoveredChanged();

private:
    friend class changeCommand;
    void set(const section &s);

    section section_;
    QUndoStack *undo;
    QList<int> selection_;
    int hovered_ = -1;
};

#endif // EDITEDSECTION_H
