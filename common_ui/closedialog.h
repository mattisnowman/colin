// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CLOSEDIALOG_H
#define CLOSEDIALOG_H

#include <QCheckBox>
#include <QDialog>
#include <QMessageBox>
#include <algorithm>

/* Asks which of the changed files should be saved before the program quits */
class closeDialog : public QDialog
{
    Q_OBJECT
public:
    struct file
    {
        QString name;
        bool isChanged;
        bool save;
    };

    closeDialog(const QList<file> &files, QWidget *parent);
    bool saves(int i) const { return checker[i]->isChecked(); }

private:
    QList<QCheckBox *> checker;
};

// Asks before a single file is closed: Save, Discard or Cancel
QMessageBox::StandardButton askToSave(QWidget *parent, const QString &name);

// The next two return false if the user cancels. save gets a document and returns false if it is not saved

template <typename Document, typename Save>
bool mayClose(QWidget *parent, Document *doc, Save save)
{
    if(!doc->isChanged())
        return true;
    const QMessageBox::StandardButton answer = askToSave(parent, doc->name());
    return answer == QMessageBox::Discard || (answer == QMessageBox::Save && save(doc));
}

template <typename Document, typename Save>
bool mayQuit(QWidget *parent, const QList<Document *> &docs, Save save)
{
    const auto isChanged = [](Document *doc)
    { return doc->isChanged(); };
    if(std::none_of(docs.begin(), docs.end(), isChanged))
        return true;
    QList<Document *> selected = docs;
    do
    {
        QList<closeDialog::file> files;
        for(Document *doc : docs)
            files.append({doc->name(), doc->isChanged(), selected.contains(doc)});
        closeDialog dialog(files, parent);
        if(dialog.exec() == QDialog::Rejected)
            return false;
        selected.clear();
        for(int i = 0; i < docs.size(); i++)
            if(dialog.saves(i))
                selected.append(docs[i]);
    } while(!std::all_of(selected.begin(), selected.end(), save));
    return true;
}

#endif // CLOSEDIALOG_H
