// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <QObject>
#include <QUndoStack>

#include "section.h"

/* The open file: the cross section, its undo stack and what is selected */
class document : public QObject
{
    Q_OBJECT
public:
    explicit document(const QString &name = QString()) :
        name_(name) {}
    ~document() { undo_.disconnect(); } // it would send signals while it is destroyed
    const section &current() const { return section_; }
    void change(const section &s, const QString &text, QList<int> selection = {}); // can be undone
    void add(const QList<part> &parts, const QString &text);                       // and select them
    QUndoStack *undoStack() { return &undo_; }

    const QList<int> &selection() const { return selection_; } // sorted
    void select(QList<int> parts);
    int hovered() const { return hovered_; } // the part below the mouse in any view, or -1
    void hover(int i);

    void deleteSelection();
    void switchHoles();                   // the selected areas become holes and the other way round
    void rotateSelection(double degrees); // about its centre, counter-clockwise
    QByteArray selectionToText() const;
    bool paste(const QByteArray &text); // next to what is there already

    const QString &path() const { return path_; } // empty if there is no file yet
    const QString &name() const { return name_; }
    bool isChanged() const { return !undo_.isClean(); }                   // since it was saved
    bool isNew() const { return path_.isEmpty() && undo_.count() == 0; } // nothing was opened, saved or drawn
    bool open(const QString &path);
    bool save(const QString &path);

    // to paste the cross section into the library of Colin
    QString forColin() const;

signals:
    void changed(); // the selection might be different too
    void selectionChanged();
    void hoveredChanged();

private:
    friend class changeCommand;
    void set(const section &s);
    void setPath(const QString &path);

    section section_;
    QUndoStack undo_;
    QList<int> selection_;
    int hovered_ = -1;
    QString name_, path_;
};

#endif // DOCUMENT_H
