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

#include "xmlreader.h"

XmlReader::XmlReader(wgv_tw *t)
{
    tw = t;
}

double XmlReader::number(const QString &name)
{
    if(!attributes().hasAttribute(name))
        return 0;
    bool ok;
    const double value = attributes().value(name).toDouble(&ok);
    if(ok && qIsFinite(value))
        return value;
    raiseError();
    return 0;
}

int XmlReader::index(const QString &name, const int &count)
{
    const double value = number(name);
    if(value >= 0 && value < count)
        return value;
    raiseError();
    return 0;
}

int XmlReader::libraryIndex(const QMap<QString, int> &map, const QString &name)
{
    const QString entry = attributes().value(name).toString();
    if(!map.contains(entry))
        raiseError();
    return map.value(entry);
}

bool XmlReader::read(QIODevice *device)
{
    setDevice(device);
    if(readNextStartElement())
    {
        if(name() == u"ColinStruct" && attributes().value("version") == u"0.01")
            readTw();
        else
            raiseError(QObject::tr("can't read file!"));
    }
    return !error();
}

bool XmlReader::read(const QByteArray &array)
{
    addData(array);
    if(readNextStartElement())
    {
        if(name() == u"ColinClipboard" && attributes().value("version") == u"0.01")
        {
            const QPointF translation(number("translationX"), number("translationZ"));
            readTw();
            for(int i = 0; i < tw->node_n(); i++)
            {
                tw->nodes[i].setX(tw->node(i).x() - translation.x());
                tw->nodes[i].setZ(tw->node(i).z() - translation.y());
            }
        }
        else if(name() == u"ColinClipboardLoad" && attributes().value("version") == u"0.01")
        {
            if(attributes().hasAttribute("set"))
                tw->commandInsert(0, wgv_bls(attributes().value("set").toString()));
            tw->commandInsert(0, load());
        }
        else
            raiseError(QObject::tr("can't read file!"));
    }
    return !error();
}

void XmlReader::readTw()
{
    while(readNextStartElement())
    {
        if(name() == u"node")
            readNode();
        else if(name() == u"beam")
            readBeam();
        else if(name() == u"load")
            readLoad();
        else if(name() == u"material")
            readMat();
        else if(name() == u"profile")
            readProfile();
        else if(name() == u"bls")
            readBLS();
        else if(name() == u"cls")
            readCLS();
        else
            skipCurrentElement();
    }
}

void XmlReader::readNode()
{
    wgv_node n(number("X"), number("Z"));
    while(readNextStartElement())
    {
        if(name() == u"bearing")
            n.setBearing(readBearing());
        else
            skipCurrentElement();
    }
    tw->commandInsert(tw->node_n(), n);
}

void XmlReader::readBeam()
{
    wgv_beam s(tw);
    s.setLeftNode(index("from", tw->node_n()));
    s.setRightNode(index("to", tw->node_n()));
    s.setMat(libraryIndex(materialMap, "material"));
    s.setQs(libraryIndex(profileMap, "profile"));

    while(readNextStartElement())
    {
        if(name() == u"joints")
        {
            for(int i = 0; i < 6; i++)
                s.setJoint(i, number(QString("j%1").arg(i)) == 1);
        }
        else if(name() == u"springs")
        {
            for(int i = 0; i < 6; i++)
            {
                const double c = number(QString("s%1").arg(i));
                if(c != 0)
                    s.setSpring(i, c);
            }
        }
        skipCurrentElement();
    }

    tw->commandInsert(tw->beam_n(), s);
}

wgv_load XmlReader::load()
{
    return wgv_load(static_cast<wgv_load::form>(index("type", int(wgv_load::forcedRotation) + 1)), 0,
                    number("Px"), number("Pz"), number("M"),
                    tw->getBLSIDbyName(attributes().value("set").toString()));
}

void XmlReader::readLoad()
{
    wgv_load l = load();
    l.setBeam(index("position", l.isOnBeam() ? tw->beam_n() : tw->node_n()));
    if(l.isDouble() && !l.has(wgv_load::Phi) && l.M() != 0)
    {
        // in older files a double load has forces and a moment
        if(l.Px() != 0 || l.Pz() != 0)
            tw->commandInsert(tw->load_n(), wgv_load(l.typ(), l.at(), l.Px(), l.Pz(), 0, l.set()));
        l.setTyp(l.isLeft() ? wgv_load::doubleMomentLeft : wgv_load::doubleMomentRight);
        l.setP(QPointF());
    }
    tw->commandInsert(tw->load_n(), l);
    skipCurrentElement();
}

void XmlReader::readBLS()
{
    wgv_bls b(attributes().value("name").toString(),
              QColor(attributes().value("color").toString()));
    if(!b.color().isValid()) // files of colin2 have no colors
        b.setColor(wgv_bls::standardColor(tw->bls_n()));
    tw->commandInsert(tw->bls_n(), b);
    skipCurrentElement();
}

void XmlReader::readCLS()
{
    wgv_cls c(attributes().value("name").toString());
    while(readNextStartElement())
    {
        if(name() == u"lschild")
        {
            const int b = tw->getCLSBLSbyName(attributes().value("blsName").toString());
            if(b != -1)
                c.addBLS(b, number("factor"));
        }
        skipCurrentElement();
    }
    tw->commandInsert(tw->cls_n(), c);
    tw->setActiveCLS(tw->cls_n() - 1, true);
}

wgv_bearing XmlReader::readBearing()
{
    wgv_bearing b;

    b.setForm(static_cast<wgv_bearing::bearings>(index("form", 2 * wgv_bearing::fphi)));
    b.setAngle(number("angle"));
    while(readNextStartElement())
    {
        if(name() == u"springs")
        {
            b.setCx(number("cX"));
            b.setCz(number("cZ"));
            b.setCphi(number("cPhi"));
        }
        skipCurrentElement();
    }
    return b;
}

void XmlReader::readMat()
{
    const QString name = attributes().value("name").toString();
    const int known = LIB.IndexFromMatByName(name);
    // older files have no density, they get the one of the library
    const double rho = known >= 0 && !attributes().hasAttribute("rho") ? LIB.mat(known).rho() : number("rho");
    const wgv_mat m(number("E"), number("alphaT"), rho, name);
    materialMap.insert(m.name(), LIB.addMissing(m));
    skipCurrentElement();
}

void XmlReader::readProfile()
{
    const wgv_profile p(number("A"), number("I"), number("h"), attributes().value("name").toString());
    profileMap.insert(p.name(), LIB.addMissing(p));
    skipCurrentElement();
}
