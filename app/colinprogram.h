// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef COLINPROGRAM_H
#define COLINPROGRAM_H

#include "colinfile.h"
#include "colinsettings.h"
#include "librarylist.h"

/* The files of Colin, its library and settings */
class colinProgram : public program
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ColinProgram)
    Q_PROPERTY(colinFile *file READ shown NOTIFY currentChanged)
    Q_PROPERTY(colinSettings *settings READ settings CONSTANT)
    Q_PROPERTY(QList<libraryList *> library READ library CONSTANT)
    Q_PROPERTY(bool canCleanLibrary READ canCleanLibrary NOTIFY currentChanged)
public:
    colinProgram();

    colinSettings *settings() override { return &settings_; }
    colinFile *shown() const { return static_cast<colinFile *>(file()); }

    QList<libraryList *> library() { return {&crossSections, &materials}; }
    bool canCleanLibrary() const; // no open file uses it
    Q_INVOKABLE void deleteUnused() { LIB.keepOnly(recentFiles()); }

    bool cancelStarted() override;
    void deselectAll() override { shown()->structure()->deselectAll(); }
    void saveSettings() const override;

protected:
    programFile *createFile(const QString &name) override { return new colinFile(name); }
    void showsOther() override;
    void opened() override;

private:
    colinSettings settings_;
    crossSectionList crossSections;
    materialList materials;
};

#endif // COLINPROGRAM_H
