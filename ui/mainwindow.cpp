// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "unitsettings.h"
#include "closedialog.h"
#include "savedialog.h"
#include "colinversion.h"
#include "xmlreader.h"
#include "xmlwriter.h"

#include <QTimer>
#include <QScreen>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent)
{
    init();
    initActions();
    initMenu();
    initToolBar();

    QSettings settings("clazzes.org", "Colin");
    restoreGeometry(settings.value("MainWindow/geometry").toByteArray());
    restoreState(settings.value("MainWindow/windowState").toByteArray());

    recentFiles = settings.value("recentFileList").toStringList();
    recentFiles.removeIf([](const QString &s)
                         { return !QFileInfo::exists(s); });

    newFile();
    foreach(QString s, qApp->arguments().mid(1)) // the first one is the program
    {
        const QFileInfo file(s);
        open(file.exists() ? file.canonicalFilePath() : s);
    }
}

MainWindow::~MainWindow()
{
}

void MainWindow::init()
{
    page = NULL;

    QIcon wIcon;
    wIcon.addPixmap(colinIcons::pixmap("node", false, 32));
    wIcon.addPixmap(colinIcons::pixmap("node", true, 128));

    setWindowIcon(wIcon);
    setWindowTitle("Colin");

    cStack = new QStackedWidget(this);
    setCentralWidget(cStack);

    libraryWidget = new libWidget(this);
    cStack->addWidget(libraryWidget);

    calcPause = new QTimer(this);
    calcPause->setSingleShot(true);
    calcPause->setInterval(300);

    connect(calcPause, &QTimer::timeout, this, &MainWindow::calculateQuietly);
}

QAction *MainWindow::newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut, bool needsFile)
{
    QAction *a = new QAction(icon, name, this);
    a->setShortcut(shortcut);
    shortcutSettings::instance().addAction(a, id, needsFile);
    addAction(a); // the shortcuts also have to work if the menu bar is hidden
    return a;
}

QAction *MainWindow::newTool(const QString &id, const QString &name, const Colin::Action &tool, const QKeySequence &shortcut,
                             const QString &description)
{
    QAction *a = newAction(id, name, colinIcons::instance().icon(tool), shortcut, true);
    a->setData(int(tool));
    a->setCheckable(true);
    a->setWhatsThis(description);
    tools->addAction(a);
    return a;
}

/* All actions of the main window. The menus and the toolbar only show them,
 * see initMenu() and initToolBar(). The text of "What's this" is the
 * description in the tooltip of the toolbar, see launchToolTip() */
void MainWindow::initActions()
{
    const colinIcons &icons = colinIcons::instance();
    const QIcon none;
    QAction *a;

    // files and tabs
    newAction("new", tr("new"), none, QKeySequence::New, false, this, &MainWindow::newFile);
    newAction("open", tr("open"), icons.icon(Colin::Open), QKeySequence::Open, false, this, &MainWindow::openT);
    newAction("save", tr("save"), icons.icon(Colin::Save), QKeySequence::Save, true, this, [this]
              { save(page->doc(), page->doc()->path()); });
    newAction("saveas", tr("save as"), none, QKeySequence::SaveAs, true, this, [this]
              { save(page->doc(), QString()); });
    newAction("closetab", tr("close tab"), none, QKeySequence(tr("Ctrl+W", "action | close tab")), false, this, [this]
              { closeTab(cStack->currentWidget()); });
    newAction("nexttab", tr("next tab"), none, QKeySequence::NextChild, false, this, [this]
              { changeTab(1); });
    newAction("previoustab", tr("previous tab"), none, QKeySequence::PreviousChild, false, this, [this]
              { changeTab(-1); });
    newAction("settings", tr("settings"), icons.icon(Colin::Settings), QKeySequence(tr("Ctrl+Space", "(Ctrl+Space) action | Settings")), false, this, [this]
              { showPage(settingsWidget); });
    newAction("library", tr("library"), icons.icon(Colin::CrossSection), QKeySequence(), false, this, [this]
              { showPage(libraryWidget); });
    newAction("quit", tr("quit"), icons.icon(Colin::Close), QKeySequence::Quit, false, this, &MainWindow::close);

    // undo and redo, the undo group enables them and changes their text
    undoA = undo.createUndoAction(this);
    undoA->setIcon(icons.icon(Colin::Undo));
    undoA->setShortcut(QKeySequence::Undo);
    shortcutSettings::instance().addAction(undoA, "undo", false, tr("undo"));
    addAction(undoA);
    redoA = undo.createRedoAction(this);
    redoA->setIcon(icons.icon(Colin::Redo));
    redoA->setShortcut(QKeySequence::Redo);
    shortcutSettings::instance().addAction(redoA, "redo", false, tr("redo"));
    addAction(redoA);

    // clipboard
    a = newAction("copy", tr("copy"), icons.icon(Colin::Copy), QKeySequence::Copy, true, this, &MainWindow::copy);
    a->setWhatsThis(tr("copy the selection to the clipboard."));
    newAction("copybase", tr("copy with basepoint"), icons.icon(Colin::Copy), QKeySequence(tr("Ctrl+Shift+C", "action | copy with basepoint")), true, this, qOverload<>(&MainWindow::copyBase));
    a = newAction("cut", tr("cut"), icons.icon(Colin::Cut), QKeySequence::Cut, true, this, &MainWindow::cut);
    a->setWhatsThis(tr("move the selection to the clipboard."));
    newAction("cutbase", tr("cut with basepoint"), icons.icon(Colin::Cut), QKeySequence(tr("Ctrl+Shift+X", "action | cut with basepoint")), true, this, &MainWindow::cutBase);
    a = newAction("paste", tr("paste"), icons.icon(Colin::Paste), QKeySequence::Paste, true, this, &MainWindow::paste);
    a->setWhatsThis(tr("paste from the clipboard."));

    // selection
    newAction("selectall", tr("select all"), none, QKeySequence::SelectAll, true, this, &MainWindow::selectAll);
    newAction("invert", tr("invert selection"), none, QKeySequence(tr("Ctrl+I", "action | invert selection")), true, this, &MainWindow::invertSelection);
    newAction("deselect", tr("deselect all"), none, QKeySequence(tr("Ctrl+Shift+A", "action | deselect")), true, this, &MainWindow::deselectAll);
    newAction("delete", tr("delete"), none, QKeySequence::Delete, true, this, [this]
              { page->tree()->deleteSelection(); });
    newAction("editintree", tr("edit in the tree"), none, QKeySequence(Qt::Key_F2), true, this, [this]
              {
                treeA->setChecked(true);
                page->sideBar()->setCurrentWidget(page->tree());
                page->tree()->editSelection(); });

    // tools, one of them is always active
    tools = new QActionGroup(this);
    newTool("nodes", tr("nodes"), Colin::drawNode, QKeySequence(tr("Ctrl+K", "Action | drawNode")),
            tr("Create new nodes by clicking on the designated position. "
               "Furthermore you might use this action to split a beam "
               "or to unite two crossing beams."));
    newTool("beams", tr("beams"), Colin::drawBeam, QKeySequence(tr("Ctrl+F", "Action | drawBeam")),
            tr("Connect nodes with beams or simply create new beams."));
    newTool("supports", tr("supports"), Colin::drawSupportHV, QKeySequence(tr("Ctrl+B", "Action | drawBearing")),
            tr("Add supports to existing nodes. "
               "Click on the arrow for more options."));
    newTool("hinges", tr("hinges"), Colin::drawJointM, QKeySequence(tr("Ctrl+J", "Action | drawHinge")),
            tr("Add hinges to the ends of beams."));
    newTool("loads", tr("loads"), Colin::drawNLoad, QKeySequence(tr("Ctrl+L", "Action | drawLoad")),
            tr("Add loads to existing beams and nodes. "
               "Click on the arrow for more options."));
    stdA = newTool("move", tr("move"), Colin::drawMove, QKeySequence(),
                   tr("move nodes and loads, or the view."));
    newTool("select", tr("select"), Colin::drawSelec, QKeySequence(tr("Ctrl+D", "action | select")),
            tr("select single objects or create a selection area. "
               "Keep Ctrl pressed to add an object to the selection."));
    newTool("zoom", tr("zoom"), Colin::drawZoomRect, QKeySequence(),
            tr("Zoom in, zoom out, and specify visible area."));
    stdA->setChecked(true);

    connect(tools, &QActionGroup::triggered, this, &MainWindow::actionSelected);

    // view
    a = newAction("zoomall", tr("zoom all"), icons.icon(Colin::drawZoomAll), QKeySequence(tr("Ctrl+E", "action | zoom all")), true, this, &MainWindow::zoomAll);
    a->setWhatsThis(tr("Adjusts the scaling of all viewports so you can see the entire structure."));
    a = newAction("scaleforces", tr("scale forces"), icons.icon(Colin::ScaleForces), QKeySequence(), true);
    a->setWhatsThis(tr("The size of forces, line loads, moments and deformations in the viewports "
                       "and of the arrows in the results at the mouse."));
    newAction("fitscales", tr("fit all scales"), icons.icon(Colin::drawZoomAll), QKeySequence(), true);
    newAction("zoomin", tr("zoom in"), icons.icon(Colin::drawZoomIn), QKeySequence::ZoomIn, true, this, &MainWindow::zoomIn);
    newAction("zoomout", tr("zoom out"), icons.icon(Colin::drawZoomOut), QKeySequence::ZoomOut, true, this, &MainWindow::zoomOut);
    a = newAction("snap", tr("snap"), icons.icon(Colin::Snap), QKeySequence(tr("Ctrl+U", "action | snap on-off")), true);
    a->setCheckable(true);
    a->setChecked(true);
    a->setWhatsThis(tr("snaps to objects, to the grid and to orthogonal directions. "
                       "Click on the arrow for more options."));
    a = newAction("view", tr("viewports"), icons.icon(Colin::Windows), QKeySequence(), true);
    a->setWhatsThis(tr("choose the visible viewports."));
    newAction("allviews", tr("show all viewports"), icons.icon(Colin::drawZoomAll), QKeySequence(), true, this, [this]
              { page->viewports()->showAll(); });
    fullScreenA = newAction("fullscreen", tr("full screen"), none, QKeySequence(Qt::Key_F11), false);
    fullScreenA->setCheckable(true);
    connect(fullScreenA, &QAction::toggled, this, &MainWindow::fullScreen);

    // calculation
    calcA = newAction("calculate", tr("calculate"), icons.icon(Colin::Calculate), QKeySequence(tr("Ctrl+R", "action | calculate")), true, this, &MainWindow::calculate);
    calcA->setWhatsThis(tr("calculates the support reactions, the internal forces and the displacements."));
    autoCalcA = newAction("autocalculate", tr("calculate after every change"), icons.icon(Colin::AutoCalculate), QKeySequence(), true);
    autoCalcA->setCheckable(true);
    connect(autoCalcA, &QAction::triggered, this, [this](bool on)
            {
                page->autoCalculate = on;
                autoCalculate(); });
    autoCalcA->setWhatsThis(tr("keeps the results up to date while you change the structure. Each file has its own setting."));

    treeA = newAction("tree", tr("side bar"), icons.icon(Colin::SideBar), QKeySequence(), true);
    treeA->setCheckable(true);
    const bool hasSpace = screen()->availableSize().width() > 600; // no phone
    treeA->setChecked(QSettings("clazzes.org", "Colin").value("MainWindow/tree", hasSpace).toBool());
    treeA->setWhatsThis(tr("show or hide the list of all nodes, beams and loads, and the steps of the calculation."));
    connect(treeA, &QAction::toggled, this, [this](bool on)
            { page->sideBar()->setVisible(on); });

    settingsWidget = new sWidget(this); // it shows all the actions
    cStack->addWidget(settingsWidget);
}

// shows the actions in a menu or a toolbar, an empty id is a separator
static void showActions(QWidget *w, const QStringList &ids)
{
    for(const QString &id : ids)
    {
        QAction *a;
        if(id.isEmpty())
        {
            a = new QAction(w);
            a->setSeparator(true);
        }
        else
            a = shortcutSettings::instance().action(id);
        Q_ASSERT(a);
        w->addAction(a);
    }
}

void MainWindow::initMenu()
{
    QMenu *filem = new QMenu(tr("&file", "menu | filemenu, keep the \"&\""), this);
    showActions(filem, {"new", "open"});
    QMenu *recentm = filem->addMenu(tr("open recent"));
    connect(filem, &QMenu::aboutToShow, recentm, [=, this]
            {
                recentm->clear();
                for(const QString &file : recentFiles)
                    recentm->addAction(QString(file).replace("&", "&&"), this, [=, this]
                                       { open(file); });
                recentm->setEnabled(!recentm->isEmpty()); });
    showActions(filem, {"", "save", "saveas", "", "closetab", "quit"});
    menuBar()->addMenu(filem);

    QMenu *editm = new QMenu(tr("&edit", "menu | editmenu, keep the \"&\""), this);
    showActions(editm, {"undo", "redo", "", "copy", "copybase", "cut", "cutbase", "paste", "",
                        "selectall", "invert", "deselect", "", "delete", "", "calculate", "autocalculate", "", "library", "settings"});
    menuBar()->addMenu(editm);

    QMenu *viewm = new QMenu(tr("&view", "menu | viewmenu, keep the \"&\""), this);
    showActions(viewm, {"zoomall", "zoomin", "zoomout", "", "snap", "", "tree", "allviews", "fullscreen"});
    menuBar()->addMenu(viewm);

    QMenu *aboutm = new QMenu(tr("&about", "menu | aboutmenu, keep the \"&\""), this);
    aboutm->addAction("Colin", this, &MainWindow::aboutMe);
    aboutm->addAction("Qt", this, &MainWindow::aboutQt);
    menuBar()->addMenu(aboutm);
}

QToolButton *MainWindow::toolButton(const QString &id) const
{
    return toolButton(shortcutSettings::instance().action(id));
}

QToolButton *MainWindow::toolButton(QAction *a) const
{
    for(cToolBar *bar : toolbars)
    {
        if(QWidget *button = bar->widgetForAction(a))
            return static_cast<QToolButton *>(button);
    }
    return NULL;
}

// The panel belongs to the button and not to the action,
// the action would be a submenu in the menu bar
void MainWindow::addPanel(const QString &id, dropDown *panel, const QToolButton::ToolButtonPopupMode &mode)
{
    toolButton(id)->setMenu(panel);
    toolButton(id)->setPopupMode(mode);
    if(mode == QToolButton::InstantPopup) // only for the shortcut, a click on the button opens the panel anyway
        connect(shortcutSettings::instance().action(id), &QAction::triggered, toolButton(id), &QToolButton::showMenu);
    connect(panel, &dropDown::aboutToShow, toolBarTip, &colinToolTip::hide);
}

// The button of the toolbar shows and starts the last used tool of the panel.
// family: is always part of the tool, even if all switches are off
void MainWindow::newToolPanel(const QString &id, const toolPanel::Mode &mode,
                              const QList<QPair<Colin::Action, QString>> &members, const int &family)
{
    QAction *a = shortcutSettings::instance().action(id);
    toolPanel *panel = new toolPanel(mode, this);
    for(const QPair<Colin::Action, QString> &t : members)
        panel->addTool(int(t.first), colinIcons::instance().icon(t.first), t.second);
    panel->setValue(a->data().toInt());
    addPanel(id, panel, QToolButton::MenuButtonPopup);

    connect(panel, &toolPanel::valueChanged, a, [=](int value)
            {
                const int tool = value | family;
                a->setIcon(colinIcons::instance().icon(Colin::Action(tool)));
                a->setData(tool);
                a->trigger(); // see actionSelected()
            });
}

void MainWindow::newSnapPanel()
{
    const colinIcons &icons = colinIcons::instance();
    QAction *a = shortcutSettings::instance().action("snap");
    toolPanel *panel = new toolPanel(toolPanel::Switches, this);
    panel->addTool(catcher::CatchedGrid, icons.icon(catcher::CatchedGrid), tr("grid"));
    panel->addTool(catcher::CatchedNode, icons.icon(catcher::CatchedNode), tr("nodes"));
    panel->addTool(catcher::CatchedCrossing, icons.icon(catcher::CatchedCrossing), tr("crossings"));
    panel->addTool(catcher::CatchedMiddle, icons.icon(catcher::CatchedMiddle), tr("middle of beams"));
    panel->addTool(catcher::CatchedBeam, icons.icon(catcher::CatchedBeam), tr("beams"));
    panel->addTool(catcher::CatchedOrthoGlob, icons.icon(catcher::CatchedOrthoGlob), tr("orthogonal"));
    panel->addTool(catcher::CatchedOrthoLokal, icons.icon(catcher::CatchedOrthoLokal), tr("orthogonal to beams"));
    panel->setValue(catcher::instance().whatsOn());
    panel->addSlider(tr("range"), "px", 10, 50, catcher::instance().catchRange());
    addPanel("snap", panel, QToolButton::MenuButtonPopup);

    connect(panel, &toolPanel::valueChanged, this, [](int value)
            { catcher::instance().setCatchOn(catcher::CatchCases(value)); });
    connect(panel, &toolPanel::sliderChanged, this, [](int value)
            { catcher::instance().setCatchRange(value); });
    connect(a, &QAction::toggled, panel, [=](bool on)
            {
                catcher::instance().setCatchOn(on);
                panel->setToolsEnabled(on); });
}

void MainWindow::newToolBar(const QString &id, const QString &title, const QStringList &actions)
{
    cToolBar *bar = new cToolBar(title, this);
    bar->setObjectName(id);
    bar->setIconSize(colinIcons::iconSize());
    bar->setMovable(false);
    showActions(bar, actions);
    addToolBar(bar);
    toolbars.append(bar);

    // Colin shows its own tooltips

    foreach(QAction *a, bar->actions())
    {
        connect(a, &QAction::hovered, this, &MainWindow::launchToolTip);
    }

    connect(bar, &cToolBar::actionTriggered, toolBarTip, &colinToolTip::hide);
    connect(bar, &cToolBar::mouseLeft, toolBarTip, &colinToolTip::hide);
}

// a toolbar that does not fit next to the one before starts a new row
void MainWindow::resizeEvent(QResizeEvent *e)
{
    QMainWindow::resizeEvent(e);
    int right = 0;
    for(cToolBar *bar : toolbars)
    {
        const int w = bar->sizeHint().width();
        const bool newRow = right > 0 && right + w > width();
        right = newRow ? w : right + w;
        if(newRow && !toolBarBreak(bar))
            insertToolBarBreak(bar);
        else if(!newRow && toolBarBreak(bar))
            removeToolBarBreak(bar);
    }
}

void MainWindow::initToolBar()
{
    const shortcutSettings &scS = shortcutSettings::instance();

    toolBarTip = new colinToolTip(this);

    newToolBar("drawbar", tr("draw"), {"tree", "", "nodes", "beams", "supports", "hinges", "loads", ""});
    newToolBar("undobar", tr("undo"), {"undo", "redo", ""});
    newToolBar("clipboardbar", tr("clipboard"), {"copy", "cut", "paste", ""});
    newToolBar("viewbar", tr("view"), {"move", "select", "", "zoomall", "zoom", "scaleforces"});
    newToolBar("calculatebar", tr("calculate"), {"calculate", "autocalculate", "", "snap", "view"});

    // spacer, moves the last toolbar to the right
    QWidget *dummy = new QWidget(this);
    dummy->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    toolbars.last()->insertWidget(scS.action("calculate"), dummy);

    newToolPanel("supports", toolPanel::Switches,
                 {{Colin::drawSupportH, tr("horizontal")},
                  {Colin::drawSupportV, tr("vertical")},
                  {Colin::drawSupportM, tr("rotation")}},
                 int(Colin::drawSupport));
    newToolPanel("hinges", toolPanel::PickOne,
                 {{Colin::drawJointN, tr("normal force")},
                  {Colin::drawJointQ, tr("shear force")},
                  {Colin::drawJointM, tr("moment")}});
    newToolPanel("loads", toolPanel::PickOne,
                 {{Colin::drawNLoad, tr("load on node")},
                  {Colin::drawMoment, tr("moment")},
                  {Colin::drawULoad, tr("uniform load")},
                  {Colin::drawILoad, tr("increasing load")},
                  {Colin::drawDLoad, tr("decreasing load")},
                  {Colin::drawTemp, tr("temperature")},
                  {Colin::drawDoubleLoad, tr("double force")},
                  {Colin::drawDoubleMoment, tr("double moment")},
                  {Colin::drawDisplacement, tr("forced displacement")},
                  {Colin::drawRotation, tr("forced rotation")}});
    newToolPanel("zoom", toolPanel::PickOne,
                 {{Colin::drawZoomIn, tr("zoom in")},
                  {Colin::drawZoomOut, tr("zoom out")},
                  {Colin::drawZoomRect, tr("zoom area")}});
    newSnapPanel();
    scales = new scalePanel(this);
    scales->addButton(scS.action("fitscales"));
    connect(scS.action("fitscales"), &QAction::triggered, scales, &scalePanel::fitAll);
    addPanel("scaleforces", scales, QToolButton::InstantPopup);
    views = new viewPanel({scS.action("allviews"), scS.action("fullscreen")}, this);
    addPanel("view", views, QToolButton::InstantPopup);

    // tabs of the open files
    tab = new tabBar("Colin", colinIcons::svgIcon("node"), this);
    tab->setMovable(false);
    tab->setAllowedAreas(Qt::BottomToolBarArea | Qt::TopToolBarArea);
    addToolBar(Qt::BottomToolBarArea, tab);

    tab->setObjectName("tabbar");
    connect(tab, &tabBar::selected, this, [this](int i)
            { showTab(tabs().at(i)); });
    connect(tab, &tabBar::closed, this, [this](int i)
            { closeTab(tabs().at(i)); });
    connect(tab, &tabBar::added, this, &MainWindow::newFile);
}

void MainWindow::keyPressEvent(QKeyEvent *e)
{
    if(!currentFile() || e->key() != Qt::Key_Escape)
    {
        QMainWindow::keyPressEvent(e);
        return;
    }

    Structure *tw = currentFile();
    if(viewPortSettings::instance().toClip() != Colin::noRequest)
        viewport::removeToPaste();
    else if(viewPortSettings::instance().toDraw() == Colin::drawMove)
        tw->deselectAll();
    else if(tw->lastObjectNode() != -1 || tw->lastObjectBeam() != -1) // the first of two clicks
    {
        tw->setlastObjectNode(-1);
        tw->setlastObjectBeam(-1);
        page->viewports()->repaintyourChildren();
    }
    else
        stdA->trigger();
}

Structure *MainWindow::currentFile() const
{
    return cStack->currentWidget() == page ? page->doc()->structure() : nullptr;
}

QList<QWidget *> MainWindow::tabs() const
{
    return QList<QWidget *>(files.begin(), files.end()) + pages;
}

void MainWindow::showTab(QWidget *w)
{
    if(page && page->isVisible()) // the last file, its page has no valid layout before it is shown
        page->saveLayout();
    filePage *file = qobject_cast<filePage *>(w);
    if(file)
        setPage(file);
    cStack->setCurrentWidget(w);

    undo.setActiveStack(file ? file->doc()->undoStack() : nullptr);
    shortcutSettings::instance().hasFile(file);
    scales->setTw(currentFile());
    libraryWidget->setRemovable(std::all_of(files.begin(), files.end(), [](filePage *p)
                                            { return p->doc()->isNew(); }));
    actualizeTabs();

    calcPause->stop();
    QMetaObject::invokeMethod(this, &MainWindow::autoCalculate, Qt::QueuedConnection);
}

void MainWindow::showPage(QWidget *w)
{
    if(!pages.contains(w))
        pages.append(w);
    showTab(w);
}

void MainWindow::closeTab(QWidget *w)
{
    filePage *file = qobject_cast<filePage *>(w);
    if(file && file->doc()->isChanged())
    {
        QMessageBox question(this);
        question.setText(tr("The file \"%1\" has been modified.").arg(file->doc()->name()));
        question.setInformativeText(tr("Do you want to save your changes?"));
        question.setStandardButtons(QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
        question.setDefaultButton(QMessageBox::Save);
        const int answer = question.exec();
        if(answer == QMessageBox::Cancel || (answer == QMessageBox::Save && !save(file->doc(), file->doc()->path())))
            return;
    }
    removeTab(w);
}

void MainWindow::removeTab(QWidget *w)
{
    if(files.size() == 1 && files.first() == w)
        newFile();
    const int i = tabs().indexOf(w);
    if(i < files.size())
    {
        files.removeAt(i);
        w->deleteLater();
    }
    else
        pages.removeOne(w);
    // the current tab stays. The file before follows if it is closed itself
    filePage *before = files[qBound(0, i - 1, int(files.size()) - 1)];
    showTab(w == cStack->currentWidget() ? before : cStack->currentWidget());
    if(w == page) // behind the settings or the library
        setPage(before);
}

void MainWindow::changeTab(int step)
{
    const QList<QWidget *> all = tabs();
    showTab(all.at((all.indexOf(cStack->currentWidget()) + step + all.size()) % all.size()));
}

void MainWindow::actualizeTabs()
{
    QList<tabBar::tab> all;
    for(filePage *p : files)
        all.append({p->doc()->name(), colinIcons::svgIcon("calc")}); // TODO: replace with a tab icon
    for(QWidget *w : pages)
        all.append({w == settingsWidget ? tr("settings") : tr("library"), QIcon()});
    tab->setTabs(all, tabs().indexOf(cStack->currentWidget()));
}

void MainWindow::newFile()
{
    addFile(new document(tr("untitled") + QString("_%1.xcs").arg(newFileCount++)));
}

void MainWindow::addFile(document *doc)
{
    filePage *file = new filePage(doc, this);
    files.append(file);
    cStack->addWidget(file);
    undo.addStack(doc->undoStack());
    connect(file->viewports(), &cWidget::basePoint, this, qOverload<const QPointF &>(&MainWindow::copyBase));
    // queued: after the change, but before it is drawn
    connect(doc->structure(), &Structure::outdated, this, &MainWindow::autoCalculate, Qt::QueuedConnection);
    showTab(file);
}

void MainWindow::setPage(filePage *file)
{
    page = file;
    page->loadLayout();
    page->sideBar()->setVisible(treeA->isChecked());
    autoCalcA->setChecked(page->autoCalculate);
    views->setViewports(page->viewports());
}

void MainWindow::open(const QString &path)
{
    for(filePage *p : files)
    {
        if(p->doc()->path() == path)
        {
            showTab(p);
            return;
        }
    }
    document *doc = new document();
    if(!doc->open(path))
    {
        delete doc;
        QMessageBox::warning(this, tr("open file"), tr("The file \"%1\" can't be opened.").arg(path));
        return;
    }
    filePage *first = files.first();
    const bool replace = files.size() == 1 && first->doc()->isNew(); // the file of the program start
    addFile(doc);
    if(replace)
        removeTab(first);
    addRecentFile(path);
}

bool MainWindow::save(document *doc, const QString &path)
{
    const QString to = pathToSave(this, path, doc->name(), tr("structures"), ".xcs");
    const bool ok = !to.isEmpty() && finishSaving(this, to, doc->save(to));
    if(ok)
        addRecentFile(doc->path());
    actualizeTabs();
    return ok;
}

void MainWindow::addRecentFile(const QString &path)
{
    recentFiles.removeAll(path);
    recentFiles.prepend(path);
    while(recentFiles.size() > 20)
        recentFiles.removeLast();
}

void MainWindow::actionSelected(QAction *a)
{
    bool hasEnum;
    for(filePage *p : files)
    {
        p->doc()->structure()->setlastObjectBeam(-1);
        p->doc()->structure()->setlastObjectNode(-1);
    }
    const Colin::Action cA = static_cast<Colin::Action>(a->data().toInt(&hasEnum));
    if(hasEnum)
    {
        viewPortSettings::instance().setCurrentAction(cA);
    }
}

void MainWindow::openT()
{
    QString fileName = QFileDialog::getOpenFileName(
        this, tr("open file"), QDir::homePath(),
        tr("structures (*.xcs)"));
    if(!fileName.isEmpty())
        open(fileName);
}

bool MainWindow::hasUnsavedFiles() const
{
    return std::any_of(files.begin(), files.end(), [](filePage *p)
                       { return p->doc()->isChanged(); });
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    if(hasUnsavedFiles())
    {
        QList<document *> docs;
        for(filePage *p : files)
            docs.append(p->doc());
        QList<document *> selected = docs;
        do
        {
            closeDialog dialog(docs, selected, this);
            if(dialog.exec() == QDialog::Rejected)
            {
                e->ignore();
                return;
            }
            selected = dialog.selected();
        } while(!std::all_of(selected.begin(), selected.end(), [this](document *doc)
                             { return save(doc, doc->path()); }));
    }
    fullScreenA->setChecked(false);
    saveSettings();
}

void MainWindow::saveSettings() const
{
    LIB.saveSettings();
    grid::instance().saveSettings();
    viewPortSettings::instance().saveSettings();
    catcher::instance().saveSettings();
    unitSettings::instance().saveSettings();
    shortcutSettings::instance().saveSettings();

    QSettings settings("clazzes.org", "Colin");
    settings.setValue("recentFileList", recentFiles);
    settings.setValue("MainWindow/geometry", saveGeometry());
    settings.setValue("MainWindow/windowState", saveState());
    page->saveLayout();
    settings.setValue("MainWindow/tree", treeA->isChecked());
}

void MainWindow::launchToolTip()
{
    // the menus have the same actions, but no tooltips
    if(QApplication::activePopupWidget())
        return;

    QAction *a = static_cast<QAction *>(QObject::sender());
    QString title = a->text();
    QString description = a->whatsThis();
    QKeySequence shortcut = a->shortcut();

    if(a == undoA)
    {
        title = tr("undo");
        description = undo.undoText();
        if(description == "")
            description = tr("nothing to undo");
    }
    else if(a == redoA)
    {
        title = tr("redo");
        description = undo.redoText();
        if(description == "")
            description = tr("nothing to redo");
    }
    else if(a == stdA)
    {
        shortcut = QKeySequence(Qt::Key_Escape); // see keyPressEvent()
    }
    else if(a == calcA && currentFile() != 0)
    {
        const int indeterminacy = currentFile()->indeterminacy();
        if(indeterminacy == 0)
            description.append("\n\n" + tr("system is statically determinate."));
        else if(indeterminacy > 0)
            description.append("\n\n" + tr("structure is statically indeterminate."));
        else
            description.append("\n\n" + tr("structure is unstable, it can move."));
        description.append(" (n = " + QString::number(indeterminacy) + ")");
    }

    if(description.isEmpty()) // separators
    {
        toolBarTip->hide();
        return;
    }
    const QToolButton *button = toolButton(a);
    toolBarTip->popup(title, description, a->icon(), shortcut,
                      button->mapToGlobal(QPoint(0, button->height())),
                      button->mapTo(this, button->rect().center()).x() > width() / 2);
}

void MainWindow::aboutMe()
{
    QMessageBox::about(this, tr("about Colin"),
                       QString(tr("Colin %1\n"

                                  "named after Colin from \"mostly harmless\" by Douglas Adams.\n\n"
                                  "Build on %2.\n\n"
#ifndef QT_NO_DEBUG
                                  "WARNING: this is the DEBUG build!\n\n"
#endif
                                  "Copyright (C) 2011 Matthias Rauter (matthias@rauter.it)\n\n"

                                  "This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License "
                                  "as published by the Free Software Foundation; either version 3 of the License, or (at your option) any later version.\n\n"

                                  "This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty "
                                  "of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.\n\n"

                                  "You should have received a copy of the GNU General Public License along with this program; if not, see http://www.gnu.org/licenses/.\n\n\n"

                                  "The icons are licensed under a Creative Commons Attribution-Noncommercial-Share Alike 3.0 License.\n\n"
                                  "See http://creativecommons.org/ for more information."
#ifdef WINDOWS_IS_BUILD_SYS
                                  ))
                           .arg("COLINVERSION")
                           .arg("BUILDDATE"));
#else
                                  ))
                           .arg(ColinVersion())
                           .arg(BuildDate()));
#endif
}

void MainWindow::aboutQt()
{
    QApplication::aboutQt();
}

void MainWindow::selectAll()
{
    currentFile()->selectAll();
    page->viewports()->repaintyourChildren();
}

void MainWindow::invertSelection()
{
    currentFile()->invertSelection();
    page->viewports()->repaintyourChildren();
}

void MainWindow::deselectAll()
{
    currentFile()->deselectAll();
    page->viewports()->repaintyourChildren();
}

void MainWindow::zoomAll()
{
    page->viewports()->zoomAll(currentFile()->boundingRect());
}

void MainWindow::deleteSelection()
{
    currentFile()->deleteSelection();
}

void MainWindow::fullScreen(const bool &on)
{
    if(on)
    {
        menuBar()->hide();
        geometryBeforeFullScreen = geometry();
        wasMaximized = isMaximized();
        showFullScreen();
    }
    else
    {
        menuBar()->show();
        if(wasMaximized)
            showMaximized();
        else
        {
            showNormal();
            setGeometry(geometryBeforeFullScreen);
        }
    }
}

// the results are written back when the thread is finished
static void startThread(Solver *w)
{
#if QT_CONFIG(thread)
    w->start();
#else
    w->run();
    w->writeBack();
#endif
}

void MainWindow::calculate()
{
    Structure *tw = currentFile();
    newsLabel *news = page->news();
    if(tw->indeterminacy() < 0)
    {
        news->showNews(tr("calculation failed"), "error");
        return;
    }

    Solver *w = new Solver(tw);
    connect(w, &Solver::calcFinished, news, [=, this]
            {
                if(tw->isCalculated() && tw == currentFile())
                    scales->autoScale();
                if(tw->isCalculated())
                    news->showNews(tr("calculation finished"));
                else
                    news->showNews(tr("calculation failed"), "error"); });
    startThread(w);
}

static const int maxNodes = 150; // more would block the window, they need a thread

void MainWindow::autoCalculate()
{
    calcPause->stop();
    Structure *tw = currentFile();
    if(!autoCalcA->isChecked() || !tw || !tw->needsCalculation() || tw->indeterminacy() < 0)
        return;
    if(tw->node_n() > maxNodes)
        calcPause->start(); // wait for a pause
    else
        calculateQuietly();
}

// without a message, and the scales only change if there were no results to see before
void MainWindow::calculateQuietly()
{
    Structure *tw = currentFile();
    const bool nothingShown = !tw->hasDeformation(); // e.g. without loads
    Solver *w = new Solver(tw);
    connect(w, &Solver::calcFinished, this, [=, this]
            {
                if(nothingShown && tw == currentFile() && tw->hasDeformation())
                    scales->autoScale(); });
    if(tw->node_n() > maxNodes)
        startThread(w);
    else
    {
        w->run(); // without a thread, drawing the structure takes longer
        w->writeBack();
    }
}

static void copySelection(const Structure &tw, const QPointF &base)
{
    if(tw.isSelectionEmpty())
        return;
    QByteArray xml;
    XmlWriter(&xml).writeSelection(tw, base);
    XmlWriter::toClipboard(xml);
}

void MainWindow::copy()
{
    copySelection(*currentFile(), QPointF());
}

void MainWindow::cut()
{
    copy();
    deleteSelection();
}

void MainWindow::paste()
{
    Structure *tw = new Structure();
    XmlReader reader(tw);
    const bool ok = reader.read(QApplication::clipboard()->text().toUtf8());

    if(ok && tw->node_n() == 0 && tw->load_n() > 0)
    {
        if(!tw->load(0).isOnBeam())
            viewPortSettings::instance().setClipBoard(Colin::pasteLoadRequestNode);
        else
            viewPortSettings::instance().setClipBoard(Colin::pasteLoadRequestBeam);
        viewport::setToPaste(tw);
    }
    else if(!ok || tw->node_n() == 0)
    {
        viewPortSettings::instance().setClipBoard(Colin::noRequest);
        delete tw;
    }
    else
    {
        viewPortSettings::instance().setClipBoard(Colin::pasteRequest);
        viewport::setToPaste(tw);
    }
}

void MainWindow::copyBase()
{
    viewPortSettings::instance().setClipBoard(Colin::copybasePointRequest);
    removeSelectionAfterCopy = false;
}

void MainWindow::cutBase()
{
    viewPortSettings::instance().setClipBoard(Colin::cutbasePointRequest);
    removeSelectionAfterCopy = true;
}

void MainWindow::copyBase(const QPointF &p)
{
    copySelection(*currentFile(), p);
    if(removeSelectionAfterCopy)
        deleteSelection();
}

void MainWindow::zoomIn()
{
    page->viewports()->zoom(1.4);
}

void MainWindow::zoomOut()
{
    page->viewports()->zoom(1. / 1.4);
}
