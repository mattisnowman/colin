// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CALCULATIONREPORT_H
#define CALCULATIONREPORT_H

#include <QQuickTextDocument>
#include <QTextBlock>

#include "csfile.h"

/* Writes all steps of the calculation into a text. Its rows are linked with the drawing */
class calculationReport : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CalculationReport)
    Q_PROPERTY(csFile *file MEMBER file WRITE setFile REQUIRED)
    Q_PROPERTY(QQuickTextDocument *page MEMBER page REQUIRED)
    Q_PROPERTY(bool isVisible MEMBER isVisible WRITE setVisible) // only written then
    Q_PROPERTY(QFont font READ font NOTIFY written)
    Q_PROPERTY(QList<QRectF> hovered MEMBER hovered NOTIFY hoveredChanged) // the rows of the part at the mouse
    Q_PROPERTY(QVariantList parts MEMBER parts NOTIFY written)             // maps with name and icon
public:
    void setFile(csFile *f);
    void setVisible(bool on);
    QFont font() const;

    Q_INVOKABLE void hover(const QPointF &mouse) { file->edited()->hover(partAt(mouse)); }
    Q_INVOKABLE void leave() { file->edited()->hover(-1); }
    Q_INVOKABLE void select(int part) { file->edited()->select({part}); }

signals:
    void written();
    void hoveredChanged();
    void showsOther(); // part with its formulas

private:
    // of the tables, each one belongs to a part
    struct row
    {
        int part;
        QTextBlock first, last;
    };

    QTextDocument *text() const { return page->textDocument(); }
    void refresh();
    void findRows();
    void findHovered();
    QRectF rectOf(const row &r) const;
    int partAt(const QPointF &p) const;
    void showSelection();

    csFile *file = nullptr;
    QQuickTextDocument *page = nullptr;
    bool isVisible = false;
    QList<row> rows;
    QList<QRectF> hovered;
    QVariantList parts;
    int partShown = 0; // the part with its formulas
};

#endif // CALCULATIONREPORT_H
