// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "editedsection.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QXmlStreamWriter>
#include <algorithm>
#include <optional>

class changeCommand : public QUndoCommand
{
public:
    changeCommand(editedSection *edited, const section &after, const QString &text) :
        QUndoCommand(text), edited(edited), before(edited->current()), after(after) {}
    void undo() override { edited->set(before); }
    void redo() override { edited->set(after); }

private:
    editedSection *edited;
    const section before, after;
};

// ------------------------------------------------------------- file format

static QByteArray toText(const section &s)
{
    QJsonArray list;
    for(const part &p : s.parts)
    {
        QJsonArray points;
        for(const QPointF &q : p.points())
            points.append(QJsonArray{q.x(), q.y()});
        list.append(QJsonObject{{"type", p.name()}, {"hole", p.isHole()}, {"points", points}, {"rotation", p.rotation()}});
    }
    return QJsonDocument(QJsonObject{{"colin-cs", 1}, {"symmetricX", s.symmetricX}, {"symmetricY", s.symmetricY}, {"parts", list}}).toJson();
}

static std::optional<section> fromText(const QByteArray &text)
{
    const QJsonObject file = QJsonDocument::fromJson(text).object();
    if(file["colin-cs"].toInt() != 1)
        return std::nullopt;
    section s;
    s.symmetricX = file["symmetricX"].toBool();
    s.symmetricY = file["symmetricY"].toBool();
    for(const QJsonValue &v : file["parts"].toArray())
    {
        QList<QPointF> points;
        for(const QJsonValue &q : v["points"].toArray())
            points.append(QPointF(q[0].toDouble(), q[1].toDouble()));
        int type = part::Rectangle;
        while(type <= part::Polygon && part::name(part::Type(type)) != v["type"].toString())
            type++;
        if(type > part::Polygon)
            return std::nullopt;
        const part p(part::Type(type), v["hole"].toBool(), points, v["rotation"].toDouble());
        if(!p.isValid())
            return std::nullopt;
        s.parts.append(p);
    }
    return s;
}

// ---------------------------------------------------------------- editedSection

void editedSection::set(const section &s)
{
    section_ = s;
    selection_.clear();
    hovered_ = -1;
    emit changed();
}

void editedSection::change(const section &s, const QString &text, QList<int> selection)
{
    if(s != section_)
        undo->push(new changeCommand(this, s, text));
    select(selection);
}

void editedSection::add(const QList<part> &parts, const QString &text)
{
    section s = section_;
    QList<int> added;
    for(const part &p : parts)
    {
        added.append(s.parts.size());
        s.parts.append(p);
    }
    change(s, text, added);
}

void editedSection::select(QList<int> parts)
{
    std::sort(parts.begin(), parts.end());
    if(parts == selection_)
        return;
    selection_ = parts;
    emit selectionChanged();
}

void editedSection::hover(int i)
{
    if(i == hovered_)
        return;
    hovered_ = i;
    emit hoveredChanged();
}

void editedSection::deleteSelection()
{
    section s = section_;
    for(int i = selection_.size() - 1; i >= 0; i--)
        s.parts.removeAt(selection_[i]);
    change(s, tr("delete"));
}

void editedSection::switchHoles()
{
    section s = section_;
    for(const int i : selection_)
        s.parts[i].setHole(!s.parts[i].isHole());
    change(s, tr("switch area and hole"), selection_);
}

void editedSection::rotateSelection(double degrees)
{
    section turned;
    for(const int i : selection_)
        turned.parts.append(section_.parts[i]);
    areaValues v = turned.values();
    if(!isPossible(v)) // e.g. only holes
    {
        for(part &p : turned.parts)
            p.setHole(false);
        v = turned.values();
    }
    section s = section_;
    for(const int i : selection_)
        s.parts[i].rotate(v.c, degrees);
    change(s, tr("rotate"), selection_);
}

QByteArray editedSection::selectionToText() const
{
    section selected;
    for(const int i : selection_)
        selected.parts.append(section_.parts[i]);
    return ::toText(selected);
}

bool editedSection::paste(const QByteArray &text)
{
    std::optional<section> pasted = fromText(text);
    if(!pasted || pasted->parts.isEmpty())
        return false;
    const double dx = section_.parts.isEmpty() ? 0 : section_.extent().right() - pasted->extent().left();
    for(part &p : pasted->parts)
        p.translate(QPointF(dx, 0));
    add(pasted->parts, tr("paste"));
    return true;
}

QByteArray editedSection::toText() const
{
    return ::toText(section_);
}

bool editedSection::read(const QByteArray &text)
{
    const std::optional<section> s = fromText(text);
    if(s)
        set(*s);
    return s.has_value();
}

QString editedSection::forColin(const QString &name) const
{
    const areaValues v = section_.values();
    const auto number = [](double d)
    { return QString::number(d, 'g', QLocale::FloatingPointShortest); };
    QString text;
    QXmlStreamWriter xml(&text);
    xml.writeStartDocument();
    xml.writeStartElement("ColinClipboard");
    xml.writeAttribute("version", "0.02");
    xml.writeEmptyElement("crossSection");
    xml.writeAttribute("name", name);
    xml.writeAttribute("A", number(v.A));
    xml.writeAttribute("I", number(v.Ix));
    xml.writeAttribute("h", number(section_.bounds().height()));
    xml.writeEndElement();
    xml.writeEndDocument();
    return text;
}
