// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CSFILE_H
#define CSFILE_H

#include "editedsection.h"
#include "partmodel.h"
#include "program.h"
#include "sectionview.h"

#include <QIODevice>

/* An open file of Colin-cs: the cross section, its tree and its drawing */
class csFile : public programFile
{
    Q_OBJECT
    QML_NAMED_ELEMENT(CsFile)
    QML_UNCREATABLE("")
    Q_PROPERTY(partModel *tree READ tree CONSTANT)
    Q_PROPERTY(sectionView *view READ view CONSTANT)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY sectionChanged)
    Q_PROPERTY(bool isPossible READ isPossible NOTIFY sectionChanged) // its values
    Q_PROPERTY(bool symmetricX READ symmetricX WRITE setSymmetricX NOTIFY sectionChanged)
    Q_PROPERTY(bool symmetricY READ symmetricY WRITE setSymmetricY NOTIFY sectionChanged)
public:
    explicit csFile(const QString &name);

    editedSection *edited() { return &edited_; }
    partModel *tree() { return &tree_; }
    sectionView *view() { return &view_; }

    bool hasSelection() const { return !edited_.selection().isEmpty(); }
    bool isPossible() const { return ::isPossible(edited_.current().values()); }
    bool symmetricX() const { return edited_.current().symmetricX; }
    bool symmetricY() const { return edited_.current().symmetricY; }
    void setSymmetricX(bool on) { setSymmetric(&section::symmetricX, on, tr("symmetric about the x axis")); }
    void setSymmetricY(bool on) { setSymmetric(&section::symmetricY, on, tr("symmetric about the y axis")); }

    Q_INVOKABLE void copy();
    Q_INVOKABLE void cut();
    Q_INVOKABLE void paste();
    Q_INVOKABLE void copyForColin();
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void deleteSelection() { edited_.deleteSelection(); }
    Q_INVOKABLE void switchHoles() { edited_.switchHoles(); }
    Q_INVOKABLE void rotate(double degrees) { edited_.rotateSelection(degrees); }

    void showSettings(); // after a change of the unit or a color

signals:
    void sectionChanged(); // or its selection
    void settingsShown();

protected:
    bool read(QIODevice *file) override { return edited_.read(file->readAll()); }
    void write(QIODevice *file) const override { file->write(edited_.toText()); }

private:
    void updateWarnings();
    void setSymmetric(bool section::*axis, bool on, const QString &step);

    editedSection edited_{undoStack()};
    partModel tree_{&edited_};
    sectionView view_{&edited_};
};

#endif // CSFILE_H
