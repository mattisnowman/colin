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

#include "xmlwriter.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QLocale>

XmlWriter::XmlWriter(QIODevice *device) :
    QXmlStreamWriter(device)
{
}

XmlWriter::XmlWriter(QByteArray *array) :
    QXmlStreamWriter(array)
{
}

void XmlWriter::toClipboard(const std::function<void(XmlWriter &)> &write)
{
    QByteArray data;
    XmlWriter writer(&data);
    write(writer);
    // as text, because a browser does not pass on other formats with Ctrl+V
    QGuiApplication::clipboard()->setText(QString::fromUtf8(data));
}

// with all digits, so it is the same number when it is read again
void XmlWriter::writeNumber(const QString &name, const double &value)
{
    writeAttribute(name, QString::number(value, 'g', QLocale::FloatingPointShortest));
}

void XmlWriter::writeLoad(const Structure &tw, const int &nr)
{
    setAutoFormatting(true);
    writeStartDocument();
    writeStartElement("ColinClipboardLoad");
    writeAttribute("version", "0.02");
    writeLoadAttributes(tw.load(nr), tw);
    writeEndElement();
    writeEndDocument();
}

void XmlWriter::writeSelection(const Structure &tw, QPointF translation)
{
    setAutoFormatting(true);
    writeStartDocument();

    writeStartElement("ColinClipboard");
    writeAttribute("version", "0.02");

    writeNumber("translationX", translation.x());
    writeNumber("translationZ", translation.y());
    writeRequredLibEntries(tw);

    // What is written already: the place in the list is the number in the clipboard.
    // Beams need their nodes and loads their beam or node, selected or not.
    QList<int> nodes, beams, sets;
    const auto nodeNr = [&](const int &i)
    {
        if(!nodes.contains(i))
        {
            writeNode(tw.node(i));
            nodes.append(i);
        }
        return nodes.indexOf(i);
    };
    const auto beamNr = [&](const int &i)
    {
        if(!beams.contains(i))
        {
            Beam b = tw.beam(i);
            b.setLeftNode(nodeNr(b.leftNodeI()));
            b.setRightNode(nodeNr(b.rightNodeI()));
            writeBeam(b);
            beams.append(i);
        }
        return beams.indexOf(i);
    };

    for(int i = 0; i < tw.node_n(); i++)
    {
        if(tw.node(i).isSelected() || (tw.node(i).hasSupport() && tw.node(i).support().isSelected()))
            nodeNr(i);
    }
    for(int i = 0; i < tw.beam_n(); i++)
    {
        if(tw.beam(i).isSelected())
            beamNr(i);
    }
    for(int i = 0; i < tw.load_n(); i++)
    {
        if(!tw.load(i).isSelected())
            continue;
        Load l = tw.load(i);
        if(l.set() >= 0 && !sets.contains(l.set()))
        {
            writeLoadSet(tw.loadSet(l.set()));
            sets.append(l.set());
        }
        l.setBeam(l.isOnBeam() ? beamNr(l.at()) : nodeNr(l.at()));
        writeLoad(l, tw);
    }

    writeEndElement(); // struct
    writeEndDocument();
}

void XmlWriter::writeTw(const Structure &tw)
{
    setAutoFormatting(true);
    writeStartDocument();

    writeStartElement("ColinStruct");
    writeAttribute("version", "0.02");
    writeRequredLibEntries(tw);

    for(int i = 0; i < tw.node_n(); i++)
        writeNode(tw.node(i));

    for(int i = 0; i < tw.beam_n(); i++)
        writeBeam(tw.beam(i));

    for(int i = 0; i < tw.loadSet_n(); i++)
        writeLoadSet(tw.loadSet(i));

    for(int i = 0; i < tw.combination_n(); i++)
        writeCombination(tw.combination(i), tw);

    for(int i = 0; i < tw.load_n(); i++)
        writeLoad(tw.load(i), tw);

    writeEndElement(); // struct
    writeEndDocument();
}

void XmlWriter::writeRequredLibEntries(const Structure &tw)
{
    QList<int> materials, crossSections; // written already
    for(int i = 0; i < tw.beam_n(); i++)
    {
        const Beam &b = tw.beam(i);
        if(!materials.contains(b.materialI()))
        {
            writeMaterial(b.material());
            materials.append(b.materialI());
        }
        if(!crossSections.contains(b.crossSectionI()))
        {
            writeCrossSection(b.crossSection());
            crossSections.append(b.crossSectionI());
        }
    }
}

void XmlWriter::writeNode(const Node &n)
{
    writeStartElement("node");
    writeNumber("X", n.x());
    writeNumber("Z", n.z());
    if(n.hasSupport())
        writeSupport(n.support());
    writeEndElement(); // node
}

void XmlWriter::writeBeam(const Beam &s)
{
    writeStartElement("beam");

    writeNumber("from", s.leftNodeI());

    writeNumber("to", s.rightNodeI());

    writeAttribute("material", s.material().name());
    writeAttribute("crossSection", s.crossSection().name());

    writeStartElement("joints");
    for(int i = 0; i < 6; i++)
        writeNumber(QString("j%1").arg(i), s.joint(i));
    writeEndElement(); // joints

    writeStartElement("springs");
    for(int i = 0; i < 6; i++)
        writeNumber(QString("s%1").arg(i), s.spring(i));
    writeEndElement(); // springs

    writeEndElement(); // beam
}

void XmlWriter::writeLoad(const Load &l, const Structure &tw)
{
    writeStartElement("load");
    writeLoadAttributes(l, tw);
    writeEndElement(); // load
}

void XmlWriter::writeLoadAttributes(const Load &l, const Structure &tw)
{
    writeNumber("type", int(l.typ()));
    writeNumber("position", l.at());
    writeNumber("Px", l.Px());
    writeNumber("Pz", l.Pz());
    writeNumber("M", l.M());
    if(l.set() >= 0)
        writeAttribute("set", tw.loadSet(l.set()).name());
}

void XmlWriter::writeLoadSet(const LoadSet &b)
{
    writeStartElement("loadSet");
    writeAttribute("name", b.name());
    writeAttribute("color", b.color().name());
    writeEndElement(); // loadSet
}

void XmlWriter::writeCombination(const Combination &c, const Structure &tw)
{
    writeStartElement("combination");
    writeAttribute("name", c.name());
    for(int i = 0; i < c.count(); i++)
    {
        writeStartElement("loadSet");
        writeAttribute("name", tw.loadSet(c.loadSet(i)).name());
        writeNumber("factor", c.fac(i));
        writeEndElement(); // loadSet
    }
    writeEndElement(); // combination
}

void XmlWriter::writeSupport(const Support &b)
{
    writeStartElement("support");
    writeNumber("form", static_cast<int>(b.form()));

    writeNumber("angle", b.angle());

    writeStartElement("springs");
    writeNumber("cX", b.c_x());
    writeNumber("cZ", b.c_z());
    writeNumber("cPhi", b.c_phi());
    writeEndElement(); // springs
    writeEndElement(); // support
}

void XmlWriter::writeMaterial(const Material &m)
{
    writeStartElement("material");
    writeAttribute("name", m.name());
    writeNumber("E", m.E());
    writeNumber("alphaT", m.alphaT());
    writeNumber("rho", m.rho());
    writeEndElement(); // material
}

void XmlWriter::writeCrossSection(const CrossSection &p)
{
    writeStartElement("crossSection");
    writeAttribute("name", p.name());
    writeNumber("A", p.A());
    writeNumber("I", p.I());
    writeNumber("h", p.h());
    writeEndElement(); // crossSection
}
