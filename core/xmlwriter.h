// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef XMLWRITER_H
#define XMLWRITER_H

#include <QXmlStreamWriter>
#include <functional>
#include "structure.h"

class XmlWriter : public QXmlStreamWriter
{
public:
    XmlWriter(QIODevice *device);
    XmlWriter(QByteArray *array);
    void writeTw(const Structure &tw);
    void writeSelection(const Structure &tw, QPointF translation = QPointF());
    void writeLoad(const Structure &tw, const int &nr);
    static void toClipboard(const std::function<void(XmlWriter &)> &write);

private:
    void writeNumber(const QString &name, const double &value);
    void writeRequredLibEntries(const Structure &tw);
    void writeNode(const Node &n);
    void writeBeam(const Beam &s);
    void writeLoad(const Load &l, const Structure &tw);
    void writeLoadAttributes(const Load &l, const Structure &tw);
    void writeLoadSet(const LoadSet &b);
    void writeCombination(const Combination &c, const Structure &tw);
    void writeSupport(const Support &b);
    void writeMaterial(const Material &m);
    void writeCrossSection(const CrossSection &p);
};

#endif // XMLWRITER_H
