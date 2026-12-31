// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATIONPART_H
#define CALCULATIONPART_H

#include <QFont>
#include <QObject>
#include <QPoint>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

#include "calculationmatrix.h"

/* A text, a matrix or a sketch on the calculation page */
class calculationPart : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CalculationPart)
    QML_UNCREATABLE("")
    Q_PROPERTY(QString kind MEMBER kind CONSTANT)
    Q_PROPERTY(bool isVisible READ isVisible NOTIFY visibleChanged)
    Q_PROPERTY(QString text READ text NOTIFY textChanged)
    Q_PROPERTY(QVariantList pieces READ pieces NOTIFY piecesChanged) // of a title, maps with a text or with choice, names and current
    Q_PROPERTY(QPoint atMouse READ atMouse NOTIFY atMouseChanged)    // column and row in the matrix
    Q_PROPERTY(bool isDeformed READ isDeformed NOTIFY deformedChanged)
public:
    explicit calculationPart(const QString &kind, QObject *parent) :
        QObject(parent), kind(kind) {}

    static constexpr QPoint nowhere = QPoint(-1, -1);

    bool isVisible() const { return visible && groupVisible; }
    void setVisible(bool on) { set(&visible, on, &calculationPart::visibleChanged); }
    void setGroupVisible(bool on) { set(&groupVisible, on, &calculationPart::visibleChanged); }
    QString text() const { return text_; }
    void setText(const QString &html) { set(&text_, html, &calculationPart::textChanged); }
    QVariantList pieces() const { return pieces_; }
    void setPieces(const QVariantList &all) { set(&pieces_, all, &calculationPart::piecesChanged); }
    bool isDeformed() const { return deformed; } // the equilibrium is the one of the deformed beam
    void setDeformed(bool on) { set(&deformed, on, &calculationPart::deformedChanged); }

    const matrix &get() const { return m; }
    void setMatrix(const matrix &m);
    QPoint atMouse() const { return atMouse_; }
    void setAtMouse(const QPoint &cell) { set(&atMouse_, cell, &calculationPart::atMouseChanged); }
    calculationMarks marksOf(const QPoint &cell) const;

signals:
    void visibleChanged();
    void textChanged();
    void piecesChanged();
    void deformedChanged();
    void matrixChanged();
    void atMouseChanged();
    void scrollWanted(const QPoint &cell, bool toCenter);

private:
    template <typename T>
    void set(T *value, const T &now, void (calculationPart::*changed)())
    {
        if(*value == now)
            return;
        *value = now;
        emit(this->*changed)();
    }

    const QString kind;
    bool visible = true, groupVisible = true;
    QString text_;
    QVariantList pieces_;
    bool deformed = false;
    matrix m;
    QPoint atMouse_ = nowhere;
    int firstMarked = -1;
};

#endif // CALCULATIONPART_H
