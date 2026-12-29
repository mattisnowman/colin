// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FILESWINDOW_H
#define FILESWINDOW_H

#include <QCloseEvent>
#include <QFileDialog>
#include <QMessageBox>
#include <QScreen>
#include <QSettings>
#include <QStackedWidget>

#include "closedialog.h"
#include "programwindow.h"
#include "papersettings.h"
#include "savedialog.h"
#include "settingspage.h"
#include "tabbar.h"

/* The tabs with the open files, and with other pages like the settings. There is always at
 * least one file. Each program has its own document and filePage, which shows a document */
template <class Document, class FilePage>
class filesWindow : public programWindow
{
public:
    void open(const QString &path) // with a message if it is not possible
    {
        const QString full = QFileInfo(path).absoluteFilePath();
        for(FilePage *p : files)
            if(p->doc()->path() == full)
            {
                showTab(p);
                return;
            }
        Document *doc = new Document();
        if(!doc->open(full))
        {
            delete doc;
            QMessageBox::warning(this, tr("open file"), tr("The file \"%1\" can't be opened.").arg(path));
            return;
        }
        FilePage *first = files.first();
        const bool replace = files.size() == 1 && first->doc()->isNew(); // the file of the program start
        addFile(doc);
        if(replace)
            removeTab(first);
        opened();
        addRecentFile(full);
    }

    bool hasUnsavedFiles() const
    {
        return std::any_of(files.begin(), files.end(), [](FilePage *p)
                           { return p->doc()->isChanged(); });
    }

    virtual void saveSettings() const
    {
        shortcutSettings::instance().saveSettings();
        paperSettings::instance().saveSettings();
        page->saveLayout();
        QSettings settings;
        settings.setValue("recentFileList", recentFiles);
        settings.setValue("MainWindow/geometry", saveGeometry());
        settings.setValue("MainWindow/windowState", saveState());
        settings.setValue("MainWindow/tree", action("tree")->isChecked());
    }

protected:
    // icon: of the files. kind: of the files with the suffix
    filesWindow(const QString &program, const QIcon &programIcon, const QIcon &icon, const QString &kind, const QString &suffix, QWidget *parent) :
        programWindow(parent), icon(icon), kind(kind), suffix(suffix)
    {
        setWindowTitle(program);
        stack = new QStackedWidget(this);
        setCentralWidget(stack);

        tabs = new tabBar(program, programIcon, this);
        tabs->setObjectName("tabbar");
        tabs->setMovable(false);
        tabs->setAllowedAreas(Qt::BottomToolBarArea | Qt::TopToolBarArea);
        addToolBar(Qt::BottomToolBarArea, tabs);
        connect(tabs, &tabBar::selected, this, [this](int i)
                { showTab(widgets().at(i)); });
        connect(tabs, &tabBar::closed, this, [this](int i)
                { closeTab(widgets().at(i)); });
        connect(tabs, &tabBar::added, this, [this]
                { newFile(); });

        initActions();

        const QSettings settings;
        recentFiles = settings.value("recentFileList").toStringList();
        recentFiles.removeIf([](const QString &s)
                             { return !QFileInfo::exists(s); });
    }

    // when all the actions and toolbars are there
    void start(settingsPage *settings)
    {
        settingsTab = settings;
        stack->addWidget(settings);
        const QSettings saved;
        restoreGeometry(saved.value("MainWindow/geometry").toByteArray());
        restoreState(saved.value("MainWindow/windowState").toByteArray());
        newFile();
    }

    virtual void prepare(FilePage *) = 0; // a new one
    virtual void showsOther() = 0;        // file or page
    virtual void opened() = 0;            // the current file, shows all of it
    virtual bool cancelStarted() = 0;     // e.g. a shape with only one point, false if there is nothing
    virtual void deselectAll() = 0;

    // Esc cancels what was started, then ends the tool, then removes the selection
    void keyPressEvent(QKeyEvent *e) override
    {
        if(e->key() != Qt::Key_Escape || !showsFile())
            programWindow::keyPressEvent(e);
        else if(cancelStarted())
            return;
        else if(action("move")->isChecked())
            deselectAll();
        else
            action("move")->trigger();
    }

    QMenu *newFileMenu(const QStringList &others)
    {
        QMenu *menu = newMenu(tr("&file", "menu | filemenu, keep the \"&\""), {"new", "open"});
        QMenu *recent = menu->addMenu(tr("open recent"));
        connect(menu, &QMenu::aboutToShow, recent, [=, this]
                {
                    recent->clear();
                    for(const QString &file : recentFiles)
                        recent->addAction(QString(file).replace("&", "&&"), this, [=, this]
                                          { open(file); });
                    recent->setEnabled(!recent->isEmpty()); });
        showActions(menu, others);
        return menu;
    }

    bool showsFile() const { return stack->currentWidget() == page; }

    void showTab(QWidget *w)
    {
        if(page && page->isVisible()) // the last file, its page has no valid layout before it is shown
            page->saveLayout();
        FilePage *file = qobject_cast<FilePage *>(w);
        if(file)
            setPage(file);
        stack->setCurrentWidget(w);
        undo.setActiveStack(file ? file->doc()->undoStack() : nullptr);
        shortcutSettings::instance().hasFile(file);
        actualizeTabs();
        showsOther();
    }

    // e.g. the settings. The title of the window is on the tab
    void showPage(QWidget *w)
    {
        if(!pages.contains(w))
            pages.append(w);
        showTab(w);
    }

    QStackedWidget *stack;
    QList<FilePage *> files;  // there is always at least one
    FilePage *page = nullptr; // the current file, still there behind the other pages
    QStringList recentFiles;

private:
    void initActions()
    {
        newAction("new", tr("new"), QIcon(), QKeySequence::New, false, this, [this]
                  { newFile(); });
        newAction("open", tr("open"), svgIcons::svgIcon("open"), QKeySequence::Open, false, this, [this]
                  {
                      const QString path = QFileDialog::getOpenFileName(this, tr("open file"), QDir::homePath(), kind + " (*" + suffix + ")");
                      if(!path.isEmpty())
                          open(path); });
        newAction("save", tr("save"), svgIcons::svgIcon("save"), QKeySequence::Save, true, this, [this]
                  { save(page->doc(), page->doc()->path()); });
        newAction("saveas", tr("save as"), QIcon(), QKeySequence::SaveAs, true, this, [this]
                  { save(page->doc(), QString()); });
        newAction("closetab", tr("close tab"), QIcon(), QKeySequence(tr("Ctrl+W", "action | close tab")), false, this, [this]
                  { closeTab(stack->currentWidget()); });
        newAction("nexttab", tr("next tab"), QIcon(), QKeySequence::NextChild, false, this, [this]
                  { changeTab(1); });
        newAction("previoustab", tr("previous tab"), QIcon(), QKeySequence::PreviousChild, false, this, [this]
                  { changeTab(-1); });
        newAction("settings", tr("settings"), svgIcons::svgIcon("settings"), QKeySequence(tr("Ctrl+,", "action | settings")), false, this, [this]
                  { showPage(settingsTab); });
        newAction("quit", tr("quit"), svgIcons::svgIcon("close"), QKeySequence::Quit, false, this, &QWidget::close);

        QAction *tree = newAction("tree", tr("side bar"), svgIcons::svgIcon("sidebar"), QKeySequence(), true);
        tree->setCheckable(true);
        const bool hasSpace = screen()->availableSize().width() > 600; // no phone
        tree->setChecked(QSettings().value("MainWindow/tree", hasSpace).toBool());
        connect(tree, &QAction::toggled, this, [this](bool on)
                { page->sideBar()->setVisible(on); });
        newAction("editintree", tr("edit in the tree"), QIcon(), QKeySequence(Qt::Key_F2), true, this, [=, this]
                  {
                      tree->setChecked(true);
                      page->sideBar()->setCurrentWidget(page->tree());
                      page->tree()->editSelection(); });
    }

    void closeEvent(QCloseEvent *e) override
    {
        writeOpenCell();
        QList<Document *> docs;
        for(FilePage *p : files)
            docs.append(p->doc());
        if(!mayQuit(this, docs, [this](Document *doc)
                    { return save(doc, doc->path()); }))
        {
            e->ignore();
            return;
        }
        action("fullscreen")->setChecked(false);
        saveSettings();
    }

    // of the tabs
    QList<QWidget *> widgets() const { return QList<QWidget *>(files.begin(), files.end()) + pages; }

    void newFile() { addFile(new Document(tr("untitled") + QString("_%1").arg(newFileCount++) + suffix)); }

    void addFile(Document *doc)
    {
        FilePage *file = new FilePage(doc, this);
        files.append(file);
        stack->addWidget(file);
        undo.addStack(doc->undoStack());
        connect(doc->undoStack(), &QUndoStack::cleanChanged, this, [this]
                { actualizeTabs(); });
        prepare(file);
        showTab(file);
    }

    void setPage(FilePage *file)
    {
        page = file;
        page->loadLayout();
        page->sideBar()->setVisible(action("tree")->isChecked());
    }

    void closeTab(QWidget *w) // asks if a changed file should be saved
    {
        writeOpenCell();
        FilePage *file = qobject_cast<FilePage *>(w);
        if(!file || mayClose(this, file->doc(), [this](Document *doc)
                             { return save(doc, doc->path()); }))
            removeTab(w);
    }

    void removeTab(QWidget *w)
    {
        if(files.size() == 1 && files.first() == w)
            newFile();
        const int i = widgets().indexOf(w);
        if(i < files.size())
        {
            files.removeAt(i);
            w->deleteLater();
        }
        else
            pages.removeOne(w);
        // the current tab stays. The file before follows if it is closed itself
        FilePage *before = files[qBound(0, i - 1, int(files.size()) - 1)];
        if(w == stack->currentWidget())
        {
            showTab(before);
            return;
        }
        if(w == page) // behind another page
            setPage(before);
        showTab(stack->currentWidget());
    }

    void changeTab(int step)
    {
        const QList<QWidget *> all = widgets();
        showTab(all.at((all.indexOf(stack->currentWidget()) + step + all.size()) % all.size()));
    }

    void actualizeTabs()
    {
        QList<tabBar::tab> all;
        for(FilePage *p : files)
            all.append({p->doc()->name() + (p->doc()->isChanged() ? "*" : ""), icon});
        for(QWidget *w : pages)
            all.append({w->windowTitle(), QIcon()});
        tabs->setTabs(all, widgets().indexOf(stack->currentWidget()));
    }

    // asks for a name if the path is empty. false: it was canceled or the file can't be written
    bool save(Document *doc, const QString &path)
    {
        const QString to = pathToSave(this, path, doc->name(), kind, suffix);
        const bool ok = !to.isEmpty() && finishSaving(this, to, doc->save(to));
        if(ok)
            addRecentFile(doc->path());
        actualizeTabs();
        return ok;
    }

    void addRecentFile(const QString &path)
    {
        recentFiles.removeAll(path);
        recentFiles.prepend(path);
        while(recentFiles.size() > 20)
            recentFiles.removeLast();
    }

    const QIcon icon;
    const QString kind, suffix;
    tabBar *tabs;
    settingsPage *settingsTab;
    QList<QWidget *> pages; // the other ones that are open
    int newFileCount = 0;
};

#endif // FILESWINDOW_H
