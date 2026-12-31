// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "shapes.h"

#include <QAbstractTextDocumentLayout>
#include <QCache>
#include <QGuiApplication>
#include <QPen>
#include <QTextBlock>
#include <QTextDocument>
#include <algorithm>
#include <ranges>

#include "drawing.h"

QPainterPath straight(const QPointF &from, const QPointF &to)
{
    QPainterPath path(from);
    path.lineTo(to);
    return path;
}

shapeList::shapeList(const QSizeF &size)
{
    const double widest = 10; // half of a line, and its ends
    seen = QRectF({}, size).adjusted(-widest, -widest, widest, widest);
}

void shapeList::add(const shape &s)
{
    const QRectF r = s.path.controlPointRect();
    if(r.right() >= seen.left() && r.left() <= seen.right() && r.bottom() >= seen.top() && r.top() <= seen.bottom())
        all.append(s);
}

void shapeList::addGradient(const QPolygonF &area, const QCanvasLinearGradient &gradient)
{
    QPainterPath path;
    path.addPolygon(area);
    add({.path = path, .gradient = gradient});
}

// the canvas has no dashes
static QPainterPath dashed(const QPainterPath &path, double width, Qt::PenStyle style)
{
    const QList<double> pattern = QPen(style).dashPattern(); // dash, gap, dash ...
    QPainterPath dashes;
    for(const QPolygonF &line : path.toSubpathPolygons())
    {
        int k = 0;
        double rest = pattern[0] * width;
        dashes.moveTo(line.first());
        for(int i = 1; i < line.size(); i++)
        {
            const QLineF side(line[i - 1], line[i]);
            const double length = side.length();
            for(double at = 0; at < length;)
            {
                const double step = qMin(rest, length - at);
                at += step;
                rest -= step;
                if(k % 2 == 0)
                    dashes.lineTo(side.pointAt(at / length));
                else
                    dashes.moveTo(side.pointAt(at / length));
                if(rest <= 0)
                    rest = pattern[++k % pattern.size()] * width;
            }
        }
    }
    return dashes;
}

void shapeList::addLine(const QPainterPath &path, double width, const QColor &color, Qt::PenStyle style, Qt::PenCapStyle ends)
{
    if(style == Qt::SolidLine)
        add({path, color, width, ends});
    else
        add({dashed(path, width, style), color, width, Qt::FlatCap});
}

void shapeList::addDot(const QPointF &middle, double radius, const QColor &color)
{
    QPainterPath path;
    path.addEllipse(middle, radius, radius);
    addFill(path, color);
}

void shapeList::addHead(const QPointF &tip, const QPointF &direction, double length, const QColor &color)
{
    QPainterPath path;
    path.addPolygon(drawing::head(tip, direction, length));
    addFill(path, color);
}

void shapeList::addArrow(const QPointF &from, const QPointF &to, double width, const QColor &color, double head, Qt::PenStyle style)
{
    const double length = QLineF(from, to).length();
    if(length == 0)
        return;
    const QPointF direction = (to - from) / length;
    if(length > head)
        addLine(straight(from, to - direction * head), width, color, style);
    addHead(to, direction, head, color);
}

void shapeList::merge()
{
    QList<shape> merged;
    for(const shape &s : std::as_const(all))
    {
        const auto same = std::find_if(merged.begin(), merged.end(), [&s](const shape &m)
                                       { return m.color == s.color && m.width == s.width && m.ends == s.ends; });
        if(same != merged.end())
        {
            same->path.addPath(s.path);
            continue;
        }
        merged.append(s);
        merged.last().path.setFillRule(Qt::WindingFill); // no holes where two areas overlap
    }
    all = merged;
}

void shapeList::removeCovered()
{
    QList<shape> free;
    for(const shape &s : std::as_const(all) | std::views::reverse)
    {
        const QPointF middle = s.path.controlPointRect().center();
        if(std::none_of(free.begin(), free.end(), [&middle](const shape &above)
                        { return above.path.controlPointRect().contains(middle); }))
            free.append(s);
    }
    std::reverse(free.begin(), free.end());
    all = free;
}

struct textLayout
{
    QSizeF size;
    QList<shape::textPiece> pieces;
};

// the layout of HTML is slow, and the same texts are needed again and again
static const textLayout &layoutOf(const QString &html, const QFont &font)
{
    static QCache<std::pair<QFont, QString>, textLayout> cache(5000);
    const std::pair key(font, html);
    if(const textLayout *known = cache.object(key))
        return *known;

    QTextDocument document;
    document.setDefaultFont(font);
    document.setDocumentMargin(0);
    document.setHtml(html);
    textLayout *t = new textLayout{document.size(), {}};
    for(QTextBlock block = document.begin(); block.isValid(); block = block.next())
        for(auto i = block.begin(); !i.atEnd(); i++)
        {
            const QTextFragment piece = i.fragment();
            const int start = piece.position() - block.position();
            const QTextLine line = block.layout()->lineForTextPosition(start);
            QPointF place = document.documentLayout()->blockBoundingRect(block).topLeft() + QPointF(line.cursorToX(start), line.y() + line.ascent());
            QFont f = piece.charFormat().font().resolve(font);
            if(piece.charFormat().verticalAlignment() == QTextCharFormat::AlignSubScript) // as Qt does it
            {
                f.setPointSize(f.pointSize() * 2 / 3);
                place.ry() += QFontMetricsF(f).height() / 6;
            }
            t->pieces.append({piece.text().remove(QChar::LineSeparator), f, place});
        }
    cache.insert(key, t);
    return *t;
}

void shapeList::addLabel(const QPointF &place, const QPointF &side, const QString &html, const QColor &ink, const QColor &background, double frameRadius)
{
    const textLayout &text = layoutOf(html, QGuiApplication::font());
    QRectF box(0, 0, qMax(text.size.width() + 6, text.size.height()), text.size.height());
    const double most = qMax(fabs(side.x()), fabs(side.y()));
    box.moveCenter(most == 0 ? place : place + QPointF(side.x() * box.width(), side.y() * box.height()) / (2 * most));

    QPainterPath path;
    path.addRoundedRect(box, frameRadius, frameRadius);
    QList<shape::textPiece> pieces = text.pieces;
    for(shape::textPiece &piece : pieces)
        piece.place += box.center() - QPointF(text.size.width(), text.size.height()) / 2;
    add({.path = path, .color = faded(background, 210), .text = pieces, .ink = ink, .isFramed = frameRadius > 0});
}
