// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef XMLREADER_H
#define XMLREADER_H

#include <QXmlStreamReader>
#include "structure.h"

class XmlReader : public QXmlStreamReader
{
    friend class Structure;

public:
    XmlReader(Structure *t);
    bool read(QIODevice *device);
    bool read(const QByteArray &array);
    void readTw();
    void readNode();
    void readBeam();
    void readLoad();
    void readMaterial();
    void readCrossSection();
    void readLoadSet();
    void readCombination();
    Support readSupport();
    const QMap<QString, int> &crossSections() const { return crossSectionMap; } // name in the file and index in the library

private:
    bool isRoot(const QString &element) const;
    double number(const QString &name);
    int index(const QString &name, const int &count); // a number from 0 to count - 1
    int libraryIndex(const QMap<QString, int> &map, const QString &name);
    Load load(); // on the first beam or node

    Structure *tw;

    QMap<QString, int> materialMap;
    QMap<QString, int> crossSectionMap;
};

#endif // XMLREADER_H
