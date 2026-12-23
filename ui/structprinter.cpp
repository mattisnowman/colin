/***********************************************************
 * Colin
 *
 * Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)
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

#include "structprinter.h"
#include "colinicons.h"
#include "unitsettings.h"
#include "loadvalue.h"

#include <algorithm>
#include <numeric>

const int headerSize = 120;
const int marging = 30;
const int fontBig = 18;
const int fontNorm = 9;

structPrinter::structPrinter(wgv_tw *t) :
    QPrinter()
{
    tw = t;
    pageCount = 1;
}

void structPrinter::print()
{
    dx = 30;
    this->setResolution(resolution() * 2);
    QPainter p(this);
    QFont f = p.font();
    f.setPointSize(6);
    p.setFont(f);
    addHeader(&p);
    p.save();

    structPainter sP;
    sP.ignoreHotSpots(true);
    sP.ignoreSelection(true);
    sP.onPaper(true);

    // the four views
    const QSizeF box(width() / 2, height() / 2 - headerSize);
    const QRectF source = tw->boundingRect();
    const QRectF target = QRectF(QPointF(0, 0), box).adjusted(2 * marging, 2 * marging, -2 * marging, -2 * marging);
    const double scale = qMin(target.width() / source.width(), (target.height() - headerSize) / source.height());
    for(int i = 0; i < 4; i++)
    {
        const Colin::Elements &elements = viewPortSettings::instance().elements(i);
        const QPointF corner((i % 2) * box.width(), (i / 2) * box.height());
        const QRectF frame = QRectF(corner, box).adjusted(2, 2, -2, -2);
        QTransform t;
        t.translate(corner.x() + target.center().x(), corner.y() + target.center().y());
        t.scale(scale, scale);
        t.translate(-source.center().x(), -source.center().y());

        p.setPen(QPen(QColor(0, 0, 0), 1));
        p.setBrush(Qt::NoBrush);
        p.drawRect(frame);
        drawElementInfo(&p, elements, frame.topLeft());
        sP.drawStruct(*tw, &p, &t, elements);
    }

    p.setBrush(Qt::NoBrush);
    p.resetTransform();
    p.translate(0, (height() - headerSize - marging));
    const unitSettings &units = unitSettings::instance();
    drawScale(&p, -100, QColor(0, 0, 0), scale, "1m");
    drawScale(&p, -120, viewPortSettings::instance().color(Colin::C_Np, false), scale * tw->scaleP() / PPREFIX, "1 " + units.Peh());
    drawScale(&p, -140, viewPortSettings::instance().color(Colin::C_Mp, false), scale * tw->scaleM() / MPREFIX, "1 " + units.Meh());
    drawScale(&p, -160, viewPortSettings::instance().color(Colin::C_Load1, false), scale * tw->scaleLineLoad() / PPREFIX, "1 " + units.Peh() + "/m");

    p.restore();

    writeMats(&p);
    writeNodes(&p);
    writeBeams(&p);
    writeLoads(&p);
    if(!tw->isCalculated())
        return;
    writeResultsNodes(&p);
    writeResultsBeams(&p);
}

void structPrinter::drawScale(QPainter *p, const int &y, const QColor &color, const double &length, const QString &text)
{
    p->setPen(QPen(color, 1));
    p->drawLine(QPointF(50, y), QPointF(50 + length, y));
    p->drawText(QRectF(50 + length + 10, y - 20, 500, 40), Qt::AlignVCenter | Qt::AlignLeft, text);
}

void structPrinter::addPage(QPainter *p)
{
    newPage();
    addHeader(p);
    dx = 30;
}

void structPrinter::addHeader(QPainter *p)
{
    p->save();
    p->translate(0, p->device()->height());
    p->setPen(QPen(QColor(0, 0, 0), 1.5));
    p->drawLine(20, -headerSize, p->device()->width() - 20, -headerSize);
    QFont f = p->font();
    f.setPointSize(18);
    p->setFont(f);
    p->drawText(QRectF(22, -headerSize + 12, 1000, 60), Qt::AlignBottom | Qt::AlignLeft, "created with [Colin]");
    p->drawText(QRectF(width() - 1022, -headerSize + 12, 1000, 60), Qt::AlignBottom | Qt::AlignRight, "clazzes.org");
    f.setPointSize(6);
    p->setFont(f);
    p->drawText(QRectF(22, -headerSize + 72, 1000, 28), Qt::AlignBottom | Qt::AlignLeft, "(" + QString(QChar(0x2184)) + ") 2011 matti");
    f.setPointSize(8);
    p->setFont(f);
    p->drawText(QRectF(22, -headerSize + 105, 1000, 28), Qt::AlignBottom | Qt::AlignLeft, filelist::instance().filename(filelist::instance().currentIndex()));
    p->drawText(QRectF(500 - 22, -headerSize + 105, this->width() - 500, 28), Qt::AlignBottom | Qt::AlignRight, tr("page") + " " + QString::number(pageCount++));

    p->restore();
}

// a new page with a title
void structPrinter::startChapter(QPainter *p, const QString &title)
{
    addPage(p);
    p->setPen(QColor(0, 0, 0));
    QFont f = p->font();
    f.setPointSize(fontBig);
    p->setFont(f);
    p->drawText(QRect(20, dx, 1200, 100), Qt::AlignTop | Qt::AlignLeft, "[" + title + "]");
    usedSpace(p->fontMetrics().height() + 5, p);
    f.setPointSize(fontNorm);
    p->setFont(f);
}

void structPrinter::startTable(QPainter *p, const QString &caption, const QStringList &header, const QList<int> &widths)
{
    columns = widths;
    row = 0;
    const int right = 30 + std::accumulate(widths.begin(), widths.end(), 0);
    const int h = p->fontMetrics().height();

    p->drawText(QRect(30, dx, right - 30, h), Qt::AlignTop | Qt::AlignLeft, caption);
    p->drawLine(30, dx + h + 2, right, dx + h + 2);
    usedSpace(h + 5, p);
    if(header.isEmpty())
        return;
    int x = 30;
    for(int i = 0; i < header.count(); i++)
    {
        p->drawText(QRect(x, dx, columns[i], h), Qt::AlignTop | Qt::AlignHCenter, header[i]);
        x += columns[i];
    }
    p->drawLine(30, dx + h + 4, right, dx + h + 4);
    usedSpace(h + 5, p);
}

void structPrinter::writeRow(QPainter *p, const QStringList &cells, const Qt::Alignment &last)
{
    const int h = p->fontMetrics().height();
    if(row++ % 2 == 0)
        p->fillRect(QRect(30, dx, std::accumulate(columns.begin(), columns.end(), 0), h), QColor(70, 70, 110, 50));
    int x = 30;
    for(int i = 0; i < cells.count(); i++)
    {
        p->drawText(QRect(x, dx, columns[i], h), Qt::AlignTop | (i == columns.count() - 1 ? last : Qt::AlignRight),
                    p->fontMetrics().elidedText(cells[i], Qt::ElideRight, columns[i]));
        x += columns[i];
    }
    usedSpace(h, p);
}

QString structPrinter::springText(const bool &locked, const double &c, const int &direction) const
{
    if(locked)
        return tr("locked");
    return c == 0 ? tr("free") : QString::number(c * unitSettings::instance().springFactor(direction), 'f', PRECISON);
}

void structPrinter::writeMats(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    startChapter(p, tr("cross sections") + " & " + tr("materials"));

    QList<int> mats, profiles; // the used ones
    for(int i = 0; i < tw->beam_n(); i++)
    {
        if(!mats.contains(tw->beam(i).MatI()))
            mats.append(tw->beam(i).MatI());
        if(!profiles.contains(tw->beam(i).ProfileI()))
            profiles.append(tw->beam(i).ProfileI());
    }

    startTable(p, tr("materials"), {"", "E[" + units.Eeh() + "]", QString(QChar(0x03B1)) + "T[1/K]"}, {300, 200, 200});
    for(const int &i : mats)
        writeRow(p, {LIB.mat(i).name(),
                     QString::number(LIB.mat(i).E() * EPREFIX, 'g', PRECISON),
                     QString::number(LIB.mat(i).alphaT(), 'g', PRECISON)});
    usedSpace(40, p);

    startTable(p, tr("cross sections"), {"", "A[" + units.Aeh() + "]", "I[" + units.Ieh() + "]", "h[" + units.heh() + "]"}, {300, 200, 200, 200});
    for(const int &i : profiles)
        writeRow(p, {LIB.Profile(i).name(),
                     QString::number(LIB.Profile(i).A() * APREFIX, 'g', PRECISON),
                     QString::number(LIB.Profile(i).I() * IPREFIX, 'g', PRECISON),
                     QString::number(LIB.Profile(i).h() * HPREFIX, 'g', PRECISON)});
}

void structPrinter::writeNodes(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    startChapter(p, tr("nodes"));
    startTable(p, tr("coordinates") + " & " + tr("supports"),
               {"", "x[m]", "z[m]", QString(QChar(0x03B1)) + "[grad]", "c_x[" + units.springUnit(0) + "]",
                "c_z[" + units.springUnit(1) + "]", QString("c_") + QChar(0x03C6) + "[" + units.springUnit(2) + "]"},
               {100, 200, 200, 200, 200, 200, 200});
    for(int i = 0; i < tw->node_n(); i++)
    {
        const wgv_node &n = tw->node(i);
        QStringList cells = {"(" + QString::number(i) + ")", QString::number(n.x(), 'f', PRECISON), QString::number(n.z(), 'f', PRECISON)};
        if(n.hasbearing())
        {
            cells << QString::number(-n.bearing().angle() * ANGLEPREFIX, 'f', PRECISON);
            for(int j = 0; j < 3; j++)
                cells << springText(n.bearing().fixed(j), n.bearing().c(j), j);
        }
        writeRow(p, cells);
    }
}

void structPrinter::writeBeams(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    const QString phi(QChar(0x03C6));
    startChapter(p, tr("beams"));
    startTable(p, tr("hinges") + " & " + tr("springs") + " c [" + units.Feh() + "] & [" + units.FMeh() + "]",
               {"", tr("left node"), tr("right node"), tr("cross section"), tr("material"),
                "cul", "cwl", "c" + phi + "l", "cur", "cwr", "c" + phi + "r"},
               {100, 130, 130, 200, 200, 110, 110, 110, 110, 110, 110});
    for(int i = 0; i < tw->beam_n(); i++)
    {
        const wgv_beam &b = tw->beam(i);
        QStringList cells = {"[" + QString::number(i) + "]", QString::number(b.leftNodeI()), QString::number(b.rightNodeI()),
                             b.Profile().name(), b.Mat().name()};
        for(int j = 0; j < 6; j++)
            cells << (b.joint(j) ? springText(false, b.spring(j), j) : "");
        writeRow(p, cells);
    }
}

void structPrinter::writeLoads(QPainter *p)
{
    startChapter(p, tr("loads"));
    writeLoadTable(p, tr("loads on nodes"), [](const wgv_load &l)
                   { return !l.isOnBeam(); });
    writeLoadTable(p, tr("loads on beams"), [](const wgv_load &l)
                   { return l.isDistributed(); });
    writeLoadTable(p, tr("temperatures"), [](const wgv_load &l)
                   { return l.isTemperature(); });
    writeLoadTable(p, tr("double loads"), [](const wgv_load &l)
                   { return l.isDouble(); });

    if(tw->cls_n() == 0)
        return;
    startTable(p, tr("load combinations"), {}, {1400});
    for(int i = 0; i < tw->cls_n(); i++)
    {
        QStringList parts;
        for(int k = 0; k < tw->cls(i).count(); k++)
            parts << QString::number(tw->cls(i).fac(k)) + QString::fromUtf8(" \u00d7 ") + tw->bls(tw->cls(i).bls(k)).name();
        QRect br;
        p->drawText(QRect(30, dx, 1400, 1000), Qt::AlignTop | Qt::AlignLeft | Qt::TextWordWrap,
                    tw->cls(i).name() + " = " + (parts.isEmpty() ? QString("0") : parts.join(" + ")), &br);
        usedSpace(br.height(), p);
    }
}

// the loads of one kind, with the numbers that this kind has
void structPrinter::writeLoadTable(QPainter *p, const QString &caption, const std::function<bool(const wgv_load &)> &ofKind)
{
    QList<int> loads;
    QStringList header = {"", tr("typ"), tr("position")};
    QList<int> widths = {100, 300, 150};
    for(int i = 0; i < tw->load_n(); i++)
        if(ofKind(tw->load(i)))
            loads.append(i);
    if(loads.isEmpty())
        return;

    QList<wgv_load::component> components;
    for(const wgv_load::component c : {wgv_load::X, wgv_load::Z, wgv_load::Phi})
    {
        if(std::none_of(loads.begin(), loads.end(), [=, this](int i)
                        { return tw->load(i).has(c); }))
            continue;
        const loadValue v(tw->load(loads.first()), c);
        components << c;
        header << v.name + " [" + v.unit + "]";
        widths << 200;
    }
    if(tw->bls_n() > 0)
    {
        header << tr("load set");
        widths << 250;
    }

    startTable(p, caption, header, widths);
    for(const int &i : loads)
    {
        const wgv_load &l = tw->load(i);
        QStringList cells = {"<" + QString::number(i) + ">", loadNames().value(int(l.typ())), QString::number(l.at())};
        for(const wgv_load::component &c : components)
            cells << (l.has(c) ? QString::number(l.value(c) * loadValue(l, c).factor, 'f', PRECISON) : "");
        if(l.set() >= 0)
            cells << tw->bls(l.set()).name();
        writeRow(p, cells);
    }
    usedSpace(15, p);
}

QString structPrinter::activeCombination() const
{
    if(tw->cls_n() == 0)
        return QString();
    return " - " + tw->cls(tw->activeCLS()).name();
}

void structPrinter::writeResultsNodes(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    const QString phi(QChar(0x03C6));
    startChapter(p, tr("results") + "(" + tr("nodes") + ")" + activeCombination());
    startTable(p, tr("deformation") + " & " + tr("reaction forces"),
               {"", "u[m]", "w[m]", phi + "[grad]", "Ax[" + units.Peh() + "]", "Az[" + units.Peh() + "]", "A" + phi + "[" + units.Meh() + "]"},
               {100, 200, 200, 200, 200, 200, 200});
    for(int i = 0; i < tw->node_n(); i++)
    {
        const wgv_node &n = tw->node(i);
        QStringList cells = {"(" + QString::number(i) + ")", QString::number(n.u(), 'e', PRECISON), QString::number(n.w(), 'e', PRECISON),
                             QString::number(n.phi() * ANGLEPREFIX, 'e', PRECISON)};
        if(n.hasbearing())
            cells << QString::number(n.Ax() * PPREFIX, 'f', PRECISON) << QString::number(n.Az() * PPREFIX, 'f', PRECISON)
                  << QString::number(n.Am() * MPREFIX, 'f', PRECISON);
        writeRow(p, cells);
    }
}

void structPrinter::writeResultsBeams(QPainter *p)
{
    const unitSettings &units = unitSettings::instance();
    startChapter(p, tr("results") + "(" + tr("beams") + ")" + activeCombination());
    startTable(p, tr("forces and deformation"), {}, {100, 200, 1200});
    for(int i = 0; i < tw->beam_n(); i++)
    {
        const wgv_beam &b = tw->beam(i);
        const QStringList functions[6] = {
            {"u(x)[m]", b.uconst().toString(1, 'e', PRECISON)},
            {"w(x)[m]", b.wconst().toString(1, 'e', PRECISON)},
            {QString(QChar(0x03C6)) + "(x)[grad]", b.phiconst().toString(ANGLEPREFIX, 'e', PRECISON)},
            {"N(x)[" + units.Peh() + "]", b.Nconst().toString(PPREFIX, 'f', PRECISON)},
            {"Q(x)[" + units.Peh() + "]", b.Qconst().toString(PPREFIX, 'f', PRECISON)},
            {"M(x)[" + units.Meh() + "]", b.Mconst().toString(MPREFIX, 'f', PRECISON)}};
        for(int j = 0; j < 6; j++)
            writeRow(p, {j == 0 ? "[" + QString::number(i) + "]" : "", functions[j][0] + " = ", functions[j][1]}, Qt::AlignLeft);
    }
}

void structPrinter::usedSpace(int h, QPainter *p)
{
    if(dx + h > height() - headerSize - 40)
        addPage(p);
    else
        dx += h + 5;
}

void structPrinter::drawElementInfo(QPainter *p, const Colin::Elements &e, const QPointF &dp_)
{
    const struct
    {
        Colin::Element element;
        Colin::Color color;
        const char *name;
    } infos[] = {{Colin::u, Colin::C_Beam, "u"},
                 {Colin::N, Colin::C_Np, "N"},
                 {Colin::Q, Colin::C_Qp, "Q"},
                 {Colin::M, Colin::C_Mp, "M"}};

    QRectF box(dp_ + QPointF(10, 10), QSizeF(p->font().pointSizeF() * 2.5, p->font().pointSizeF() * 4));
    p->save();
    for(const auto &info : infos)
    {
        if(!e.testFlag(info.element))
            continue;
        p->setPen(viewPortSettings::instance().color(info.color, false));
        p->drawRect(box);
        p->drawText(box, info.name, Qt::AlignHCenter | Qt::AlignVCenter);
        box.translate(box.width() + 5, 0);
    }
    p->restore();
}
