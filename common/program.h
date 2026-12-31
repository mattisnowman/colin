// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PROGRAM_H
#define PROGRAM_H

#include <QAbstractListModel>
#include <QString>
#include <QUndoStack>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include "settingsmodel.h"

/* An open file: where it is saved and its undo stack. The programs add what is in it */
class programFile : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ProgramFile)
    QML_UNCREATABLE("")
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString path READ path NOTIFY changed)
    Q_PROPERTY(bool isChanged READ isChanged NOTIFY changed)
    Q_PROPERTY(QUndoStack *undoStack READ undoStack CONSTANT)
    Q_PROPERTY(QStringList warnings READ warnings NOTIFY warningsChanged)
public:
    ~programFile() { undoStack_.disconnect(); } // it would send signals while it is destroyed

    const QString &name() const { return name_; }
    const QString &path() const { return path_; }                             // empty if there is no file yet
    bool isChanged() const { return !undoStack_.isClean(); }                  // since it was saved
    bool isNew() const { return path_.isEmpty() && undoStack_.count() == 0; } // nothing was opened, saved or drawn
    QUndoStack *undoStack() { return &undoStack_; }
    bool open(const QString &path);
    bool save(const QString &path);
    const QStringList &warnings() const { return warnings_; }

signals:
    void changed();
    void warningsChanged();
    void news(const QString &title, const QString &icon = "warning");

protected:
    explicit programFile(const QString &name) :
        name_(name) {}
    virtual bool read(QIODevice *file) = 0; // false if something is wrong in it
    virtual void write(QIODevice *file) const = 0;
    void setWarnings(const QStringList &now);

private:
    void setPath(const QString &path);

    QString name_, path_;
    QUndoStack undoStack_;
    QStringList warnings_;
};

struct undoStackForQml
{
    Q_GADGET
    QML_FOREIGN(QUndoStack)
    QML_ANONYMOUS
};

/* What both programs have in common: the open files, which are followed by the other pages
 * like the settings, and what the mouse snaps to. There is always at least one file. The
 * window with its actions, menus and dialogs is QML */
class program : public QAbstractListModel
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Program)
    QML_UNCREATABLE("")
    Q_PROPERTY(QString name READ name CONSTANT)
    Q_PROPERTY(QString suffix READ suffix CONSTANT)
    Q_PROPERTY(QString kind READ kind CONSTANT) // of the files with the suffix
    Q_PROPERTY(QString icon READ icon CONSTANT)
    Q_PROPERTY(QString fileIcon READ fileIcon CONSTANT)
    Q_PROPERTY(int current READ current NOTIFY currentChanged)
    Q_PROPERTY(programFile *file READ file NOTIFY currentChanged)
    Q_PROPERTY(bool showsFile READ showsFile NOTIFY currentChanged)
    Q_PROPERTY(settingsModel *settings READ settings CONSTANT)
    Q_PROPERTY(bool isSnapping MEMBER isSnapping NOTIFY snapChanged)
    Q_PROPERTY(int snaps MEMBER snaps NOTIFY snapChanged)         // what it snaps to, flags of the program
    Q_PROPERTY(int snapRange MEMBER snapRange NOTIFY snapChanged) // pixels
    Q_PROPERTY(QStringList recentFiles READ recentFiles NOTIFY recentFilesChanged)
public:
    enum roles
    {
        Title = Qt::UserRole,
        File,
        Page
    };

    int rowCount(const QModelIndex & = {}) const override { return files.size() + pages.size(); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override { return {{Title, "title"}, {File, "file"}, {Page, "page"}}; }

    QString name() const { return name_; }
    QString suffix() const { return suffix_; }
    QString kind() const { return kind_; }
    QString icon() const { return icon_; }
    QString fileIcon() const { return fileIcon_; }
    virtual settingsModel *settings() = 0;
    int current() const { return current_; }
    programFile *file() const { return file_; } // the last one behind the other pages
    bool showsFile() const { return current_ < files.size(); }
    const QStringList &recentFiles() const { return recentFiles_; }

    Q_INVOKABLE void show(int tab);
    Q_INVOKABLE void showPage(const QString &id, const QString &title);
    Q_INVOKABLE void newFile();
    Q_INVOKABLE void open(const QUrl &url) { openPath(url.toLocalFile()); }
    Q_INVOKABLE void openPath(const QString &path);
    Q_INVOKABLE bool save(programFile *file, const QUrl &url = {}); // where it was saved before without one
    Q_INVOKABLE void removeTab(int tab);
    Q_INVOKABLE QList<QObject *> changedFiles() const;
    Q_INVOKABLE virtual bool cancelStarted() = 0; // false if nothing was started
    Q_INVOKABLE virtual void deselectAll() = 0;
    Q_INVOKABLE virtual void saveSettings() const;
    Q_INVOKABLE static void aboutQt();

signals:
    void currentChanged();
    void recentFilesChanged();
    void snapChanged();
    void failed(const QString &message); // to open or to save a file

protected:
    program(const QString &name, const QString &kind, const QString &suffix, const QString &icon, const QString &fileIcon, int snaps);

    virtual programFile *createFile(const QString &name) = 0;
    virtual void showsOther() {} // file or page
    virtual void opened() = 0;   // the current file, shows all of it

    QList<programFile *> files;
    bool isSnapping = true;
    int snaps, snapRange;

private:
    void addFile(programFile *f);
    void addRecentFile(const QString &path);
    void updateTabs() { emit dataChanged(index(0), index(rowCount() - 1)); }

    const QString name_, kind_, suffix_;
    const QString icon_, fileIcon_;
    struct page
    {
        QString id, title;
    };
    QList<page> pages;
    programFile *file_ = nullptr;
    int current_ = 0;
    QStringList recentFiles_;
    int newFileCount = 0;
    int sideBarWidth;
};

#endif // PROGRAM_H
