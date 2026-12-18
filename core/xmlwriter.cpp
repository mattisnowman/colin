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
#include <QMimeData>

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
    QMimeData *mimeData = new QMimeData();
    mimeData->setData("text/colinfile", data);
    QGuiApplication::clipboard()->setMimeData(mimeData);
}

// with all digits, so it is the same number when it is read again
void XmlWriter::writeNumber(const QString &name, const double &value)
{
    writeAttribute(name, QString::number(value, 'g', QLocale::FloatingPointShortest));
}

void XmlWriter::writeLoad(const wgv_tw &tw, const int &nr)
{
    setAutoFormatting(true);
    writeStartDocument();
    writeStartElement("ColinClipboardLoad");
    writeAttribute("version", "0.01");
    writeLoadAttributes(tw.load(nr), tw);
    writeEndElement();
    writeEndDocument();
}

void XmlWriter::writeSelection(const wgv_tw &tw, QPointF translation)
{
    setAutoFormatting(true);
    writeStartDocument();

    writeStartElement("ColinClipboard");
    writeAttribute("version", "0.01");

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
            wgv_beam b = tw.beam(i);
            b.setLeftNode(nodeNr(b.leftNodeI()));
            b.setRightNode(nodeNr(b.rightNodeI()));
            writeBeam(b);
            beams.append(i);
        }
        return beams.indexOf(i);
    };

    for(int i = 0; i < tw.node_n(); i++)
    {
        if(tw.node(i).isSelected() || (tw.node(i).hasbearing() && tw.node(i).bearing().isSelected()))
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
        wgv_load l = tw.load(i);
        if(l.set() >= 0 && !sets.contains(l.set()))
        {
            writeBLS(tw.bls(l.set()));
            sets.append(l.set());
        }
        l.setBeam(l.isOnBeam() ? beamNr(l.at()) : nodeNr(l.at()));
        writeLoad(l, tw);
    }

    writeEndElement(); // struct
    writeEndDocument();
}

void XmlWriter::writeTw(const wgv_tw &tw)
{
    setAutoFormatting(true);
    writeStartDocument();

    writeStartElement("ColinStruct");
    writeAttribute("version", "0.01");
    writeRequredLibEntries(tw);

    for(int i = 0; i < tw.node_n(); i++)
        writeNode(tw.node(i));

    for(int i = 0; i < tw.beam_n(); i++)
        writeBeam(tw.beam(i));

    for(int i = 0; i < tw.bls_n(); i++)
        writeBLS(tw.bls(i));

    for(int i = 0; i < tw.cls_n(); i++)
        writeCLS(tw.cls(i), tw);

    for(int i = 0; i < tw.load_n(); i++)
        writeLoad(tw.load(i), tw);

    writeEndElement(); // struct
    writeEndDocument();
}

void XmlWriter::writeRequredLibEntries(const wgv_tw &tw)
{
    QList<int> mats, profiles; // written already
    for(int i = 0; i < tw.beam_n(); i++)
    {
        const wgv_beam &b = tw.beam(i);
        if(!mats.contains(b.MatI()))
        {
            writeMat(b.Mat());
            mats.append(b.MatI());
        }
        if(!profiles.contains(b.ProfileI()))
        {
            writeProfile(b.Profile());
            profiles.append(b.ProfileI());
        }
    }
}

void XmlWriter::writeNode(const wgv_node &n)
{
    writeStartElement("node");
    writeNumber("X", n.x());
    writeNumber("Z", n.z());
    if(n.hasbearing())
        writeBearing(n.bearing());
    writeEndElement(); // node
}

void XmlWriter::writeBeam(const wgv_beam &s)
{
    writeStartElement("beam");

    writeNumber("from", s.leftNodeI());

    writeNumber("to", s.rightNodeI());

    writeAttribute("material", s.Mat().name());
    writeAttribute("profile", s.Profile().name());

    if(s.hasJoints())
    {
        writeStartElement("joints");
        for(int i = 0; i < 6; i++)
            writeNumber(QString("j%1").arg(i), s.joint(i));
        writeEndElement(); // joints

        writeStartElement("springs");
        for(int i = 0; i < 6; i++)
            writeNumber(QString("s%1").arg(i), s.spring(i));
        writeEndElement(); // springs
    }

    writeEndElement(); // beam
}

void XmlWriter::writeLoad(const wgv_load &l, const wgv_tw &tw)
{
    writeStartElement("load");
    writeLoadAttributes(l, tw);
    writeEndElement(); // load
}

void XmlWriter::writeLoadAttributes(const wgv_load &l, const wgv_tw &tw)
{
    writeNumber("type", l.typ());
    writeNumber("position", l.at());
    writeNumber("Px", l.Px());
    writeNumber("Pz", l.Pz());
    writeNumber("M", l.M());
    if(l.set() >= 0)
        writeAttribute("set", tw.bls(l.set()).name());
}

void XmlWriter::writeBLS(const wgv_bls &b)
{
    writeStartElement("bls");
    writeAttribute("name", b.name());
    writeAttribute("color", b.color().name());
    writeEndElement(); // bls
}

void XmlWriter::writeCLS(const wgv_cls &c, const wgv_tw &tw)
{
    writeStartElement("cls");
    writeAttribute("name", c.name());
    for(int i = 0; i < c.count(); i++)
    {
        writeStartElement("lschild");
        writeAttribute("blsName", tw.bls(c.bls(i)).name());
        writeNumber("factor", c.fac(i));
        writeEndElement(); // lschild
    }
    writeEndElement(); // cls
}

void XmlWriter::writeBearing(const wgv_bearing &b)
{
    writeStartElement("bearing");
    writeNumber("form", static_cast<int>(b.form()));

    writeNumber("angle", b.angle());

    writeStartElement("springs");
    writeNumber("cX", b.c_x());
    writeNumber("cZ", b.c_z());
    writeNumber("cPhi", b.c_phi());
    writeEndElement(); // springs
    writeEndElement(); // bearing
}

void XmlWriter::writeMat(const wgv_mat &m)
{
    writeStartElement("material");
    writeAttribute("name", m.name());
    writeNumber("E", m.E());
    writeNumber("alphaT", m.alphaT());
    writeEndElement(); // material
}

void XmlWriter::writeProfile(const wgv_profile &p)
{
    writeStartElement("profile");
    writeAttribute("name", p.name());
    writeNumber("A", p.A());
    writeNumber("I", p.I());
    writeNumber("h", p.h());
    writeEndElement(); // profile
}
