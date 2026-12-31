// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "resulttables.h"

#include <algorithm>
#include <array>
#include <QLocale>
#include <QMimeData>

#include "structure.h"
#include "unitsettings.h"

using table = QList<QStringList>; // the first row has the names of the columns

static const Unit meters = {"m"};

static QString nameOf(const int &object)
{
    return "#" + QString::number(object);
}

static QString column(const QString &name, const Unit &unit)
{
    return name + " [" + unit.name + "]";
}

static QString cell(const double &value, const Unit &unit)
{
    return unit.number(value).replace(".", QLocale().decimalPoint());
}

static QStringList combinationNames(const Structure &tw)
{
    return tw.combination_n() > 0 ? tw.combinationNames(tw.activeResults()) : QStringList(QObject::tr("all loads"));
}

struct nodeColumn
{
    QString name;
    Unit unit;
    double NodeResult::*value;
};

static table nodeTable(const Structure &tw, const bool &onlySupports, const QList<nodeColumn> &columns)
{
    table t({{QObject::tr("node"), QObject::tr("combination")}});
    for(const nodeColumn &c : columns)
        t[0] << column(c.name, c.unit);

    const QList<const Result *> results = tw.activeResults();
    for(int i = 0; i < tw.node_n(); i++)
    {
        for(int k = 0; k < results.size() && (tw.node(i).hasSupport() || !onlySupports); k++)
        {
            t.append({nameOf(i), combinationNames(tw).at(k)});
            for(const nodeColumn &c : columns)
                t.last() << cell(results.at(k)->nodes.at(i).*c.value, c.unit);
        }
    }
    return t;
}

// the smallest and the biggest N, Q and M of every beam, with the other forces at the same place
static table beamTable(const Structure &tw)
{
    const QStringList names = {"N", "Q", "M"};
    const Unit units[] = {unitSettings::instance().force(), unitSettings::instance().force(), unitSettings::instance().moment()};
    table t({{QObject::tr("beam"), "", column("x", meters)}});
    for(int f = 0; f < 3; f++)
        t[0] << column(names[f], units[f]);
    t[0] << QObject::tr("combination");

    struct section
    {
        double x;
        std::array<double, 3> forces;
        QString combination;
    };
    const QList<const Result *> results = tw.activeResults();
    for(int i = 0; i < tw.beam_n(); i++)
    {
        const double l = tw.beam(i).l();
        QList<section> sections;
        for(int k = 0; k < results.size(); k++)
        {
            const BeamResult &b = *results.at(k)->beams.at(i);
            for(const double &x : QList<double>{0, l} + b.extremesN + b.extremesQ + b.extremesM)
                if(x >= 0 && x <= l)
                    sections.append({x, {b.N(x), b.Q(x), b.M(x)}, combinationNames(tw).at(k)});
        }
        for(int f = 0; f < 3; f++)
        {
            const auto isSmaller = [f](const section &a, const section &b)
            { return a.forces[f] < b.forces[f]; };
            const auto addRow = [&](const QString &name, const section &s)
            {
                t.append({nameOf(i), name + " " + names[f], cell(s.x, meters)});
                for(int j = 0; j < 3; j++)
                    t.last() << cell(s.forces[j], units[j]);
                t.last() << s.combination;
            };
            addRow("min", *std::min_element(sections.begin(), sections.end(), isSmaller));
            addRow("max", *std::max_element(sections.begin(), sections.end(), isSmaller));
        }
    }
    return t;
}

// LibreOffice and Excel can have another decimal point than the system, they would
// read 9,157 as 9157. So a number also has its value in the attributes they know
static QString htmlCell(const QString &text)
{
    bool isNumber;
    const double value = unitSettings::toNumber(text, &isNumber);
    const QString attributes = isNumber ? QString(" sdval='%1' sdnum='1033;' x:num='%1'").arg(value, 0, 'g', 15) : "";
    return "<td" + attributes + ">" + text.toHtmlEscaped() + "</td>";
}

QMimeData *resultTables(const Structure &tw)
{
    const unitSettings &units = unitSettings::instance();
    const QString phi = QChar(0x03C6);
    const QPair<QString, table> tables[] = {
        {QObject::tr("Support reactions"), nodeTable(tw, true, {{"Ax", units.force(), &NodeResult::ax}, {"Az", units.force(), &NodeResult::az}, {"A" + phi, units.moment(), &NodeResult::am}})},
        {QObject::tr("Internal forces"), beamTable(tw)},
        {QObject::tr("Displacements"), nodeTable(tw, false, {{"u", units.displacement(), &NodeResult::u}, {"w", units.displacement(), &NodeResult::w}, {phi, units.rotation(), &NodeResult::phi}})}};

    QString text, html = "<html xmlns:x='urn:schemas-microsoft-com:office:excel'>";
    for(const auto &[title, rows] : tables)
    {
        text += title + "\n";
        html += "<p><b>" + title + "</b></p><table border='1' cellspacing='0' cellpadding='4'>";
        for(const QStringList &row : rows)
        {
            text += row.join("\t") + "\n";
            html += "<tr>";
            for(const QString &c : row)
                html += htmlCell(c);
            html += "</tr>";
        }
        text += "\n";
        html += "</table>";
    }
    QMimeData *data = new QMimeData;
    data->setText(text);
    data->setHtml(html + "</html>");
    return data;
}
