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
