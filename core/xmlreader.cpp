// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "xmlreader.h"

XmlReader::XmlReader(Structure *t)
{
    tw = t;
}

bool XmlReader::isRoot(const QString &element) const
{
    return name() == element && attributes().value("version") == u"0.02";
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
        {
            tw->commandSecondOrder(number("secondOrder") == 1);
            readTw();
        }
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
            const bool hasBase = attributes().hasAttribute("translationX");
            QPointF base(number("translationX"), number("translationZ"));
            readTw();
            if(!hasBase && tw->node_n() > 0)
                base = tw->node(0).toQPointF();
            for(int i = 0; i < tw->node_n(); i++)
            {
                tw->nodes[i].setX(tw->node(i).x() - base.x());
                tw->nodes[i].setZ(tw->node(i).z() - base.y());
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
        else if(name() == u"crossSection")
            readCrossSection();
        else if(name() == u"loadSet")
            readLoadSet();
        else if(name() == u"combination")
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
        if(name() == u"support")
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
    s.setCrossSection(libraryIndex(crossSectionMap, "crossSection"));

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
    tw->commandInsert(tw->load_n(), l);
    skipCurrentElement();
}

void XmlReader::readLoadSet()
{
    tw->commandInsert(tw->loadSet_n(), LoadSet(attributes().value("name").toString(),
                                               QColor(attributes().value("color").toString())));
    skipCurrentElement();
}

void XmlReader::readCombination()
{
    Combination c(attributes().value("name").toString());
    while(readNextStartElement())
    {
        if(name() == u"loadSet")
        {
            const int b = tw->getCombinedSetByName(attributes().value("name").toString());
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
    const Material m(number("E"), number("alphaT"), number("rho"), attributes().value("name").toString());
    materialMap.insert(m.name(), LIB.addMissing(m));
    skipCurrentElement();
}

void XmlReader::readCrossSection()
{
    const CrossSection p(number("A"), number("I"), number("h"), attributes().value("name").toString());
    crossSectionMap.insert(p.name(), LIB.addMissing(p));
    skipCurrentElement();
}
