// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CSPROGRAM_H
#define CSPROGRAM_H

#include "csfile.h"
#include "cssettings.h"

/* The files of Colin-cs, and the tool that draws in all of them */
class csProgram : public program
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CsProgram)
    Q_PROPERTY(csFile *file READ shown NOTIFY currentChanged)
    Q_PROPERTY(csSettings *settings READ settings CONSTANT)
    Q_PROPERTY(bool drawsHoles MEMBER drawsHoles NOTIFY holeChanged)
    Q_PROPERTY(bool isHole READ isHole NOTIFY holeChanged) // what is drawn now, Shift is the other way round
    Q_PROPERTY(bool canPaste READ canPaste NOTIFY clipboardChanged)
public:
    csProgram();

    csSettings *settings() override { return &settings_; }
    csFile *shown() const { return static_cast<csFile *>(file()); }
    bool isHole() const { return drawsHoles != (isShiftHeld && sectionView::draws(tool)); }
    bool canPaste() const;

    Q_INVOKABLE void startTool(int t); // a sectionView::Tool
    bool cancelStarted() override { return shown()->view()->escape(); }
    void deselectAll() override { shown()->edited()->select({}); }
    void saveSettings() const override;

signals:
    void holeChanged();
    void clipboardChanged();

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

    programFile *createFile(const QString &name) override { return new csFile(name); }
    void showsOther() override;
    void opened() override { shown()->view()->zoomAll(); }

private:
    void applySwitches(); // to the current file
    void holdShift(bool on);

    csSettings settings_;
    sectionView::Tool tool = sectionView::Move;
    bool drawsHoles = false;
    bool isShiftHeld = false;
};

#endif // CSPROGRAM_H
