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

XmlReader::XmlReader(Structure *t)
{
    tw = t;
}

// The files of version 0.01 have other names for supports (bearing), load sets (bls),
// combinations (cls) and cross sections (profile)
bool XmlReader::isRoot(const QString &element) const
{
    const auto version = attributes().value("version");
    return name() == element && (version == u"0.02" || version == u"0.01");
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
        if(isRoot("ColinStruct"))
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
        if(isRoot("ColinClipboard"))
        {
            const QPointF translation(number("translationX"), number("translationZ"));
            readTw();
            for(int i = 0; i < tw->node_n(); i++)
            {
                tw->nodes[i].setX(tw->node(i).x() - translation.x());
                tw->nodes[i].setZ(tw->node(i).z() - translation.y());
            }
        }
        else if(isRoot("ColinClipboardLoad"))
        {
            if(attributes().hasAttribute("set"))
                tw->commandInsert(0, LoadSet(attributes().value("set").toString()));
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
            readMaterial();
        else if(name() == u"crossSection" || name() == u"profile")
            readCrossSection();
        else if(name() == u"loadSet" || name() == u"bls")
            readLoadSet();
        else if(name() == u"combination" || name() == u"cls")
            readCombination();
        else
            skipCurrentElement();
    }
}

void XmlReader::readNode()
{
    Node n(number("X"), number("Z"));
    while(readNextStartElement())
    {
        if(name() == u"support" || name() == u"bearing")
            n.setSupport(readSupport());
        else
            skipCurrentElement();
    }
    tw->commandInsert(tw->node_n(), n);
}

void XmlReader::readBeam()
{
    Beam s(tw);
    s.setLeftNode(index("from", tw->node_n()));
    s.setRightNode(index("to", tw->node_n()));
    s.setMaterial(libraryIndex(materialMap, "material"));
    s.setCrossSection(libraryIndex(crossSectionMap, attributes().hasAttribute("profile") ? "profile" : "crossSection"));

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

Load XmlReader::load()
{
    return Load(static_cast<Load::form>(index("type", int(Load::forcedRotation) + 1)), 0,
                number("Px"), number("Pz"), number("M"),
                tw->getLoadSetIDbyName(attributes().value("set").toString()));
}

void XmlReader::readLoad()
{
    Load l = load();
    l.setBeam(index("position", l.isOnBeam() ? tw->beam_n() : tw->node_n()));
    if(l.isDouble() && !l.has(Load::Phi) && l.M() != 0)
    {
        // in older files a double load has forces and a moment
        if(l.Px() != 0 || l.Pz() != 0)
            tw->commandInsert(tw->load_n(), Load(l.typ(), l.at(), l.Px(), l.Pz(), 0, l.set()));
        l.setTyp(l.isLeft() ? Load::doubleMomentLeft : Load::doubleMomentRight);
        l.setP(QPointF());
    }
    tw->commandInsert(tw->load_n(), l);
    skipCurrentElement();
}

void XmlReader::readLoadSet()
{
    LoadSet b(attributes().value("name").toString(),
              QColor(attributes().value("color").toString()));
    if(!b.color().isValid()) // files of colin2 have no colors
        b.setColor(LoadSet::standardColor(tw->loadSet_n()));
    tw->commandInsert(tw->loadSet_n(), b);
    skipCurrentElement();
}

void XmlReader::readCombination()
{
    Combination c(attributes().value("name").toString());
    while(readNextStartElement())
    {
        if(name() == u"loadSet" || name() == u"lschild")
        {
            const int b = tw->getCombinedSetByName(attributes().value(name() == u"loadSet" ? "name" : "blsName").toString());
            if(b != -1)
                c.addLoadSet(b, number("factor"));
        }
        skipCurrentElement();
    }
    tw->commandInsert(tw->combination_n(), c);
    tw->setActiveCombination(tw->combination_n() - 1, true);
}

Support XmlReader::readSupport()
{
    Support b;

    b.setForm(static_cast<Support::supports>(index("form", 2 * Support::fphi)));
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

void XmlReader::readMaterial()
{
    const QString name = attributes().value("name").toString();
    const int known = LIB.IndexFromMaterialByName(name);
    // older files have no density, they get the one of the library
    const double rho = known >= 0 && !attributes().hasAttribute("rho") ? LIB.material(known).rho() : number("rho");
    const Material m(number("E"), number("alphaT"), rho, name);
    materialMap.insert(m.name(), LIB.addMissing(m));
    skipCurrentElement();
}

void XmlReader::readCrossSection()
{
    const CrossSection p(number("A"), number("I"), number("h"), attributes().value("name").toString());
    crossSectionMap.insert(p.name(), LIB.addMissing(p));
    skipCurrentElement();
}
