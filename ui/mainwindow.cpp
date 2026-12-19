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

#include "mainwindow.h"
#include "unitsettings.h"
#include "closedialog.h"
#include "savefile.h"
#include "colinversion.h"

#include <QTimer>
#include <QPrintDialog>
#include <QPrinter>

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
    autoCalcA->setChecked(settings.value("MainWindow/autoCalculate").toBool());

    for(int i = 0; i < 5; i++)
    {
        tV->setColumnWidth(i, settings.value(QString("tree/columnwidth%1").arg(i), 60).toInt());
    }
    wgv_tw dummy;
    currentTw = &dummy;

    setTw(NULL);
    autoOpen();
}

MainWindow::~MainWindow()
{
}

void MainWindow::init()
{
    currentTw = NULL;

    QIcon wIcon;
    wIcon.addPixmap(colinIcons::pixmap("node", false, 32));
    wIcon.addPixmap(colinIcons::pixmap("node", true, 128));

    setWindowIcon(wIcon);
    setWindowTitle(tr("Colin - 42"));

    cStack = new QStackedWidget(this);
    setCentralWidget(cStack);

    newWidget = new nWidget(this);
    centralWidget = new cWidget(this);

    settingsWidget = NULL;

    cStack->addWidget(newWidget);
    cStack->addWidget(centralWidget);

    tV = new treeView(this);
    // on the first start only the tree is shown, later restoreState() decides
    treeSideBar = new QDockWidget(tr("tree structure"), this);
    treeSideBar->setWidget(tV);
    treeSideBar->setObjectName("tree model");
    addDockWidget(Qt::LeftDockWidgetArea, treeSideBar);

    historySideBar = new QDockWidget(tr("history"), this);
    historySideBar->setWidget(new QUndoView(filelist::instance().undoGroup(), this));
    historySideBar->setObjectName("history");
    addDockWidget(Qt::RightDockWidgetArea, historySideBar);
    historySideBar->hide();

    libSideBar = new QDockWidget(tr("library"), this);
    libSideBar->setWidget(new libSidebar(this));
    libSideBar->setObjectName("library");
    addDockWidget(Qt::RightDockWidgetArea, libSideBar);
    libSideBar->hide();

    calcInfo = new colinToolTip(this);
    calcInfoHider = new QTimer(this);
    calcPause = new QTimer(this);
    calcPause->setSingleShot(true);
    calcPause->setInterval(300);

    connect(calcInfoHider, SIGNAL(timeout()),
                                  calcInfo, SLOT(hide()));
    connect(calcPause, SIGNAL(timeout()),
                              this, SLOT(calculate()));

    connect(&filelist::instance(), SIGNAL(currentChanged(wgv_tw*)),
                                          this, SLOT(setTw(wgv_tw*)));

    connect(&filelist::instance(), SIGNAL(fileClosed()),
                                          this, SLOT(activateLibDelButton()));

    connect(&filelist::instance(), SIGNAL(currentChanged(int)),
                                          this, SLOT(setCWidget(int)));

    connect(&filelist::instance(), SIGNAL(currentChanged(int)),
                                          this, SLOT(hideSideBars(int)));

    connect(newWidget->newB, SIGNAL(clicked()),
                                    this, SLOT(newT()));

    connect(newWidget->openB, SIGNAL(clicked()),
                                     this, SLOT(openT()));

    connect(newWidget->libB, SIGNAL(clicked()),
                                    this, SLOT(delLib()));

    connect(newWidget->settingsB, SIGNAL(clicked()),
                                         &filelist::instance(), SLOT(showSettings()));

    connect(centralWidget, SIGNAL(basePoint(QPointF)),
                                  this, SLOT(copyBase(QPointF)));

    QWidget *r = new resultVisualWidget(this);
    this->installEventFilter(r);
    r->hide();
}

QAction *MainWindow::newAction(const QString &id, const QString &name, const QIcon &icon, const QKeySequence &shortcut,
                               bool needsFile, const QObject *receiver, const char *slot, const QString &oldName)
{
    QAction *a = new QAction(icon, name, this);
    a->setShortcut(shortcut);
    if(receiver)
        connect(a, SIGNAL(triggered()), receiver, slot);
    shortcutSettings::instance().addAction(a, id, needsFile, QString(), oldName);
    addAction(a); // the shortcuts also have to work if the menu bar is hidden
    return a;
}

QAction *MainWindow::newTool(const QString &id, const QString &name, const Colin::Action &tool, const QKeySequence &shortcut,
                             const QString &description, const QString &oldName)
{
    QAction *a = newAction(id, name, colinIcons::instance().icon(tool), shortcut, true, NULL, NULL, oldName);
    a->setData(int(tool));
    a->setCheckable(true);
    a->setWhatsThis(description);
    tools->addAction(a);
    return a;
}

QAction *MainWindow::newDockAction(const QString &id, const QString &name, QDockWidget *dock)
{
    QAction *a = newAction(id, name, QIcon(), QKeySequence(), true);
    a->setCheckable(true);
    connect(a, SIGNAL(triggered(bool)),
                      dock, SLOT(setVisible(bool)));
    connect(dock, SIGNAL(visibilityChanged(bool)),
                         a, SLOT(setChecked(bool)));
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
    newAction("newtab", tr("new tab"), none, QKeySequence::AddTab, false, this, SLOT(newTab()));
    newAction("new", tr("new"), none, QKeySequence::New, false, this, SLOT(newT()));
    newAction("open", tr("open"), icons.icon(Colin::Open), QKeySequence::Open, false, this, SLOT(openT()));
    newAction("print", tr("print"), none, QKeySequence::Print, true, this, SLOT(print()));
    newAction("save", tr("save"), icons.icon(Colin::Save), QKeySequence::Save, true, this, SLOT(saveCurrent()));
    newAction("saveas", tr("save as"), none, QKeySequence::SaveAs, true, this, SLOT(saveAsT()));
    newAction("closetab", tr("close tab"), none, QKeySequence(tr("Ctrl+W", "action | close tab")), false,
              this, SLOT(closeTab()));
    newAction("nexttab", tr("next tab"), none, QKeySequence::NextChild, false,
              &filelist::instance(), SLOT(nextTab()));
    newAction("previoustab", tr("previous tab"), none, QKeySequence::PreviousChild, false,
              &filelist::instance(), SLOT(previousTab()));
    newAction("settings", tr("settings"), icons.icon(Colin::Settings), QKeySequence(tr("Ctrl+Space", "(Ctrl+Space) action | Settings")), false,
              &filelist::instance(), SLOT(showSettings()));
    newAction("quit", tr("quit"), icons.icon(Colin::Close), QKeySequence::Quit, false, this, SLOT(close()));

    // undo and redo, the undo group enables them and changes their text
    undoA = filelist::instance().undoGroup()->createUndoAction(this);
    undoA->setIcon(icons.icon(Colin::Undo));
    undoA->setShortcut(QKeySequence::Undo);
    shortcutSettings::instance().addAction(undoA, "undo", false, tr("undo"));
    addAction(undoA);
    redoA = filelist::instance().undoGroup()->createRedoAction(this);
    redoA->setIcon(icons.icon(Colin::Redo));
    redoA->setShortcut(QKeySequence::Redo);
    shortcutSettings::instance().addAction(redoA, "redo", false, tr("redo"));
    addAction(redoA);

    // clipboard
    a = newAction("copy", tr("copy"), icons.icon(Colin::Copy), QKeySequence::Copy, true, this, SLOT(copy()));
    a->setWhatsThis(tr("copy selection into clipboard."));
    newAction("copybase", tr("copy with basepoint"), icons.icon(Colin::Copy), QKeySequence(tr("Ctrl+Shift+C", "action | copy with basepoint")), true,
              this, SLOT(copyBase()));
    a = newAction("cut", tr("cut"), icons.icon(Colin::Cut), QKeySequence::Cut, true, this, SLOT(cut()));
    a->setWhatsThis(tr("move selection into clipboard."));
    newAction("cutbase", tr("cut with basepoint"), icons.icon(Colin::Cut), QKeySequence(tr("Ctrl+Shift+X", "action | cut with basepoint")), true,
              this, SLOT(cutBase()));
    a = newAction("paste", tr("paste"), icons.icon(Colin::Paste), QKeySequence::Paste, true, this, SLOT(paste()));
    a->setWhatsThis(tr("paste from clipboard"));

    // selection
    newAction("selectall", tr("select all"), none, QKeySequence::SelectAll, true, this, SLOT(selectAll()));
    newAction("invert", tr("invert selection"), none, QKeySequence(tr("Ctrl+I", "action | invert selection")), true,
              this, SLOT(invertSelection()));
    newAction("deselect", tr("deselect all"), none, QKeySequence(tr("Ctrl+Shift+A", "action | deselect")), true,
              this, SLOT(deselectAll()), "deselct all");
    newAction("delete", tr("delete"), none, QKeySequence::Delete, true, this, SLOT(deleteSelection()));
    newAction("editintree", tr("edit in the tree"), none, QKeySequence(Qt::Key_F2), true, tV, SLOT(editSelection()));

    // tools, one of them is always active
    tools = new QActionGroup(this);
    newTool("nodes", tr("nodes"), Colin::drawNode, QKeySequence(tr("Ctrl+K", "Action | drawNode")),
            tr("Create new nodes by clicking on the designated position. "
               "Furthermore you might use this action to split a beam "
               "or to unite two crossing beams."),
            "draw Nodes");
    newTool("beams", tr("beams"), Colin::drawBeam, QKeySequence(tr("Ctrl+F", "Action | drawBeam")),
            tr("Connect nodes with beams or simply create new beams."),
            "draw beams");
    newTool("supports", tr("supports"), Colin::drawBearingHV, QKeySequence(tr("Ctrl+B", "Action | drawBearing")),
            tr("Add supports to existing nodes. "
               "Click on the arrow for more options."),
            "draw support");
    newTool("hinges", tr("hinges"), Colin::drawJointM, QKeySequence(tr("Ctrl+J", "Action | drawHinge")),
            tr("define hinges."),
            "draw joints");
    newTool("loads", tr("loads"), Colin::drawNLoad, QKeySequence(tr("Ctrl+L", "Action | drawLoad")),
            tr("Add loads to existing beams and nodes. "
               "Click on the arrow for more options."),
            "draw loads");
    stdA = newTool("move", tr("move"), Colin::drawMove, QKeySequence(),
                   tr("move everything you want and even sometimes things you don't want! (beta, you know..!?)"));
    newTool("select", tr("select"), Colin::drawSelec, QKeySequence(tr("Ctrl+D", "action | select")),
            tr("select single objects or create a selection area. "
               "Keep Ctrl pressed to add an object to the selection."));
    newTool("zoom", tr("zoom"), Colin::drawZoomRect, QKeySequence(),
            tr("Zoom in, zoom out, and specify visible area."));
    stdA->setChecked(true);

    connect(tools, SIGNAL(triggered(QAction*)),
                          this, SLOT(actionSelected(QAction*)));

    // view
    a = newAction("zoomall", tr("zoom all"), icons.icon(Colin::drawZoomAll), QKeySequence(tr("Ctrl+E", "action | zoom all")), true,
                  this, SLOT(zoomAll()), "zoom all");
    a->setWhatsThis(tr("Adjusts the scaling of all viewports so you can see the entire structure. "
                       "To adjust the visual scaling of loads, forces and deformations click on the arrow."));
    newAction("zoomin", tr("zoom in"), icons.icon(Colin::drawZoomIn), QKeySequence::ZoomIn, true, this, SLOT(zoomIn()));
    newAction("zoomout", tr("zoom out"), icons.icon(Colin::drawZoomOut), QKeySequence::ZoomOut, true, this, SLOT(zoomOut()));
    a = newAction("snap", tr("snap"), icons.icon(Colin::Snap), QKeySequence(tr("Ctrl+U", "action | snap on-off")), true);
    a->setCheckable(true);
    a->setChecked(true);
    a->setWhatsThis(tr("object-, grid- and orthogonalsnap. "
                       "Click on the arrow for more options."));
    a = newAction("view", tr("viewports"), icons.icon(Colin::Windows), QKeySequence(), true, this, SLOT(openViewPanel()));
    a->setWhatsThis(tr("adjust viewports."));
    newAction("allviews", tr("show all viewports"), icons.icon(Colin::drawZoomAll), QKeySequence(), true,
              centralWidget, SLOT(showAll()));
    fullScreenA = newAction("fullscreen", tr("full screen"), none, QKeySequence(Qt::Key_F11), false);
    fullScreenA->setCheckable(true);
    connect(fullScreenA, SIGNAL(toggled(bool)),
                                this, SLOT(fullScreen(bool)));

    // calculation
    calcA = newAction("calculate", tr("calculate"), icons.icon(Colin::Calculate), QKeySequence(tr("Ctrl+R", "action | calculate")), true,
                      this, SLOT(calculate()));
    calcA->setWhatsThis(tr("ben thinks this is self-explanatory!"));
    autoCalcA = newAction("autocalculate", tr("calculate after every change"), none, QKeySequence(), true,
                          this, SLOT(autoCalculate()));
    autoCalcA->setCheckable(true);

    // side bars
    newDockAction("tree", tr("tree structure"), treeSideBar);
    newDockAction("library", tr("library"), libSideBar);
    newDockAction("history", tr("history"), historySideBar);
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
    QMenu *filem = new QMenu(tr("&file", "menu | filemenu(don't remve the \"&\""), this);
    showActions(filem, {"newtab", "new", "open", "", "print", "", "save", "saveas", "", "closetab", "quit"});
    menuBar()->addMenu(filem);

    QMenu *editm = new QMenu(tr("&edit", "menu | editmenu(don't remve the \"&\""), this);
    showActions(editm, {"undo", "redo", "", "copy", "copybase", "cut", "cutbase", "paste", "",
                        "selectall", "invert", "deselect", "", "delete", "", "calculate", "autocalculate", "", "settings"});
    menuBar()->addMenu(editm);

    QMenu *viewm = new QMenu(tr("&view", "menu | viewmenu(don't remve the \"&\""), this);
    showActions(viewm, {"zoomall", "zoomin", "zoomout", "", "snap", "", "allviews", "fullscreen"});
    menuBar()->addMenu(viewm);

    QMenu *windowm = new QMenu(tr("&windows", "menu | windowmenu(don't remve the \"&\""), this);
    showActions(windowm, {"tree", "library", "history"});
    menuBar()->addMenu(windowm);

    QMenu *aboutm = new QMenu(tr("&about", "menu | aboutmenu(don't remve the \"&\""), this);
    aboutm->addAction("Colin", this, SLOT(aboutMe()));
    aboutm->addAction("Qt", this, SLOT(aboutQt()));
    menuBar()->addMenu(aboutm);
}

QToolButton *MainWindow::toolButton(const QString &id) const
{
    return static_cast<QToolButton *>(toolbar->widgetForAction(shortcutSettings::instance().action(id)));
}

// The panel belongs to the button and not to the action,
// the action would be a submenu in the menu bar
void MainWindow::addPanel(const QString &id, dropDown *panel, const QToolButton::ToolButtonPopupMode &mode)
{
    toolButton(id)->setMenu(panel);
    toolButton(id)->setPopupMode(mode);
    connect(panel, SIGNAL(aboutToShow()),
                          toolBarTip, SLOT(hide()));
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

void MainWindow::initToolBar()
{
    const shortcutSettings &scS = shortcutSettings::instance();

    toolBarTip = new colinToolTip(this);

    toolbar = new cToolBar(tr("toolbar"), this);
    toolbar->setIconSize(colinIcons::iconSize());
    showActions(toolbar, {"nodes", "beams", "supports", "hinges", "loads", "",
                          "undo", "redo", "", "copy", "cut", "paste", "",
                          "move", "select", "", "zoomall", "zoom"});

    // spacer, moves the following actions to the right
    QWidget *dummy = new QWidget(toolbar);
    dummy->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    toolbar->addWidget(dummy);

    showActions(toolbar, {"calculate", "", "snap", "view"});

    newToolPanel("supports", toolPanel::Switches,
                 {{Colin::drawBearingH, tr("horizontal")},
                  {Colin::drawBearingV, tr("vertical")},
                  {Colin::drawBearingM, tr("rotation")}},
                 int(Colin::drawBearing));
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
                  {Colin::drawDoubleLoad, tr("double load")}});
    newToolPanel("zoom", toolPanel::PickOne,
                 {{Colin::drawZoomIn, tr("zoom in")},
                  {Colin::drawZoomOut, tr("zoom out")},
                  {Colin::drawZoomRect, tr("zoom area")}});
    newSnapPanel();
    scales = new scalePanel(this);
    addPanel("zoomall", scales, QToolButton::MenuButtonPopup);
    dropDown *calcPanel = new dropDown(this);
    calcPanel->addButton(autoCalcA);
    addPanel("calculate", calcPanel, QToolButton::MenuButtonPopup);
    addPanel("view", new viewPanel(centralWidget, {scS.action("allviews"), scS.action("fullscreen")}, this),
             QToolButton::InstantPopup);

    toolbar->setMovable(false);
    addToolBar(toolbar);

    // tabs of the open files
    tab = new cTabBar(this);
    tab->setMovable(false);
    tab->setAllowedAreas(Qt::BottomToolBarArea | Qt::TopToolBarArea);
    addToolBar(Qt::BottomToolBarArea, tab);

    tab->setObjectName("tabbar");
    toolbar->setObjectName("toolbar");

    // Colin shows its own tooltips

    foreach(QAction *a, toolbar->actions())
    {
        connect(a, SIGNAL(hovered()),
                          this, SLOT(launchToolTip()));
    }

    connect(toolbar, SIGNAL(actionTriggered(QAction*)),
                            toolBarTip, SLOT(hide()));

    connect(toolbar, SIGNAL(mouseLeft()),
                            toolBarTip, SLOT(hide()));
}

void MainWindow::keyPressEvent(QKeyEvent *e)
{
    if(filelist::instance().currentIndex() < 0)
    {
        QMainWindow::keyPressEvent(e);
        return;
    }

    if(e->key() == Qt::Key_Escape)
    {
        if(viewPortSettings::instance().toClip() == Colin::pasteRequest)
        {
            viewport::removeToPaste();
            return;
        }
        if(viewPortSettings::instance().toClip() == Colin::copybasePointRequest ||
           viewPortSettings::instance().toClip() == Colin::cutbasePointRequest)
        {
            viewPortSettings::instance().setClipBoard(Colin::noRequest);
            return;
        }

        const Colin::Action toD = viewPortSettings::instance().toDraw();

        if(!filelist::instance().currentFile()->isSelectionEmpty())
        {
            filelist::instance().currentFile()->deselectAll();
            return;
        }
        if(toD == Colin::drawMove)
            return;
        if(toD == Colin::drawBeam ||
           toD == Colin::drawNLoad ||
           toD == Colin::drawMoment)
        {
            // everything that is drawn with two clicks
            if(filelist::instance().currentFile()->lastObjectNode() != -1)
            {
                filelist::instance().currentFile()->setlastObjectNode(-1);
                centralWidget->repaintyourChildren();
                // back to the first drawing step
            }
            else
            {
                stdA->trigger(); // a second Escape selects the standard action
            }
            return;
        }
        else if(toD == Colin::drawULoad ||
                toD == Colin::drawDLoad ||
                toD == Colin::drawILoad ||
                toD == Colin::drawTemp)
        {
            // everything that is drawn with two clicks on a beam
            if(filelist::instance().currentFile()->lastObjectBeam() != -1)
            {
                filelist::instance().currentFile()->setlastObjectBeam(-1);
                centralWidget->repaintyourChildren();
                // back to the first drawing step
            }
            else
            {
                stdA->trigger();
            }
            return;
        }
        else if(toD == Colin::drawDoubleLoad)
        {
            if(filelist::instance().currentFile()->lastObjectBeam() != -1)
            {
                filelist::instance().currentFile()->setlastObjectBeam(-1);
                filelist::instance().currentFile()->setlastObjectNode(-1);
                centralWidget->repaintyourChildren();
            }
            else
            {
                stdA->trigger();
            }
            return;
        }
        else
        {
            stdA->trigger();
            return;
        }
    }

    QMainWindow::keyPressEvent(e);
}

void MainWindow::setTw(wgv_tw *tw)
{
    if(tw == NULL)
    {
        if(currentTw != NULL)
        {
            if(treeSideBar->isHidden())
                treeShown = false;
            else
                treeShown = true;
            if(historySideBar->isHidden())
                historyShown = false;
            else
                historyShown = true;
            if(libSideBar->isHidden())
                libShown = false;
            else
                libShown = true;
        }
        treeSideBar->hide();
        historySideBar->hide();
        libSideBar->hide();
    }
    else
    {
        cStack->setCurrentIndex(1);
        if(historyShown)
            historySideBar->show();
        if(treeShown)
            treeSideBar->show();
        if(libShown)
            libSideBar->show();
    }

    shortcutSettings::instance().hasFile(tw == 0 ? false : true);
    currentTw = tw;

    calcPause->stop();
    // queued: after the change, but before it is drawn
    if(tw)
        connect(tw, SIGNAL(outdated()),
                           this, SLOT(autoCalculate()), Qt::ConnectionType(Qt::QueuedConnection | Qt::UniqueConnection));
    QMetaObject::invokeMethod(this, &MainWindow::autoCalculate, Qt::QueuedConnection);

    activateLibDelButton();
}

void MainWindow::newT()
{
    wgv_tw *tw = new wgv_tw();
    filelist::instance().append(tw);
}

void MainWindow::newTab()
{
    filelist::instance().showNew();
}

void MainWindow::closeTab()
{
    closeFile(filelist::instance().currentIndex(), this);
}

void MainWindow::settings()
{
    if(settingsWidget == 0)
    {
        settingsWidget = new sWidget(this);
        cStack->addWidget(settingsWidget);
    }
    cStack->setCurrentWidget(settingsWidget);

    connect(&filelist::instance(), SIGNAL(deleteSWid()),
                                          this, SLOT(closeSettings()));

    connect(settingsWidget, SIGNAL(closeMe()),
                                   this, SLOT(closeSettings()));
}

void MainWindow::closeSettings()
{
    delete settingsWidget;
    settingsWidget = 0;
    setCWidget(filelist::instance().currentIndex());
}

void MainWindow::setCWidget(int i)
{
    if(i == filelist::StartPage)
    {
        cStack->setCurrentWidget(newWidget);
    }
    else if(i == filelist::SettingsPage)
    {
        settings();
    }
    else
    {
        cStack->setCurrentWidget(centralWidget);
    }
}

// only for the shortcut, a click on the button opens the panel anyway
void MainWindow::openViewPanel()
{
    toolButton("view")->showMenu();
}

void MainWindow::actionSelected(QAction *a)
{
    bool hasEnum;
    for(int i = 0; i < filelist::instance().filecount(); i++)
    {
        filelist::instance().file(i)->setlastObjectBeam(-1);
        filelist::instance().file(i)->setlastObjectNode(-1);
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
        tr("colin structs (*.xcs)"));
    if(!fileName.isEmpty())
        filelist::instance().openT(fileName);
}

void MainWindow::autoOpen()
{
    foreach(QString s, qApp->arguments())
    {
        filelist::instance().openT(QFileInfo(s).canonicalFilePath());
    }
}

void MainWindow::saveCurrent()
{
    saveFile(filelist::instance().currentIndex(), this);
}

void MainWindow::saveAsT()
{
    saveFileAs(filelist::instance().currentIndex(), this);
}

void MainWindow::closeEvent(QCloseEvent *e)
{
    bool somethingToSave(false);

    filelist &fL = filelist::instance();
    for(int i = 0; i < fL.filecount(); i++)
    {
        if(fL.isChanged(i))
        {
            somethingToSave = true;
        }
    }
    if(somethingToSave)
    {
        closeDialog *dia = new closeDialog(this);
        dia->exec();
        if(dia->result() == QDialog::Rejected)
        {
            e->setAccepted(false);
            delete dia;
            return;
        }
        delete dia;
    }
    grid::instance().saveSettings();
    filelist::instance().saveSettings();
    viewPortSettings::instance().saveSettings();
    catcher::instance().saveSettings();
    unitSettings::instance().saveSettings();
    shortcutSettings::instance().saveSettings();

    fullScreenA->setChecked(false);
    QSettings settings("clazzes.org", "Colin");
    settings.setValue("MainWindow/geometry", saveGeometry());
    settings.setValue("MainWindow/windowState", saveState());
    settings.setValue("MainWindow/autoCalculate", autoCalcA->isChecked());

    for(int i = 0; i < 5; i++)
    {
        settings.setValue(QString("tree/columnwidth%1").arg(i), tV->columnWidth(i));
    }
}

// below a button of the toolbar
void MainWindow::showToolTip(colinToolTip *tip, QAction *a, const QString &title, const QString &description,
                             const QKeySequence &shortcut)
{
    const QRect button = toolbar->actionGeometry(a);
    tip->popup(title, description, a->icon(), shortcut,
               toolbar->mapToGlobal(QPoint(button.left(), toolbar->height())),
               button.center().x() > toolbar->width() / 2);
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
        description = filelist::instance().undoGroup()->undoText();
        if(description == "")
            description = tr("nothing to undo");
    }
    else if(a == redoA)
    {
        title = tr("redo");
        description = filelist::instance().undoGroup()->redoText();
        if(description == "")
            description = tr("nothing to redo");
    }
    else if(a == stdA)
    {
        shortcut = QKeySequence(Qt::Key_Escape); // see keyPressEvent()
    }
    else if(a == calcA && filelist::instance().currentFile() != 0)
    {
        const int statBestimmt = filelist::instance().currentFile()->bestimmt();
        if(statBestimmt == 0)
            description.append("\n\n" + tr("system is statically determinate."));
        else if(statBestimmt > 0)
            description.append("\n\n" + tr("structure is statically indeterminate."));
        else
            description.append("\n\n" + tr("sry, but this is a kinematic problem."));
        description.append(" (n = " + QString::number(statBestimmt) + " )");
    }

    if(description.isEmpty()) // separators
        toolBarTip->hide();
    else
        showToolTip(toolBarTip, a, title, description, shortcut);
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
                                  "Copyright (C) 2011 Matthias Rauter(matthias.rauter@student.uibk.ac.at)\n\n"

                                  "This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License "
                                  "as published by the Free Software Foundation; either version 3 of the License, or (at your option) any later version.\n\n"

                                  "This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty "
                                  "of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.\n\n"

                                  "You should have received a copy of the GNU General Public License along with this program; if not, see http://www.gnu.org/licenses/.\n\n\n"

                                  "The icons are licensed under a Creative Commons Attribution-Noncommercial-Share Alike 3.0 License.\n\n"
                                  "See http://creativecommons.org/ for more information.\n\n"

                                  "Thanks to Pongo, Ben, Anouck, Neo and ibcl."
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

void MainWindow::hideSideBars(const int &i)
{
    if(i < 0)
    {
        libSideBar->hide();
        treeSideBar->hide();
        historySideBar->hide();
    }
}

void MainWindow::selectAll()
{
    filelist::instance().currentFile()->selectAll();
    centralWidget->repaintyourChildren();
}

void MainWindow::invertSelection()
{
    filelist::instance().currentFile()->invertSelection();
    centralWidget->repaintyourChildren();
}

void MainWindow::deselectAll()
{
    filelist::instance().currentFile()->deselectAll();
    centralWidget->repaintyourChildren();
}

void MainWindow::zoomAll()
{
    if(filelist::instance().currentFile() == NULL)
        return;
    QRectF bR = filelist::instance().currentFile()->boundingRect();

    for(int i = 0; i < centralWidget->viewCount(); i++)
        centralWidget->zoomRect(i, bR);
}

void MainWindow::deleteSelection()
{
    filelist::instance().currentFile()->deleteSelection();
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

void MainWindow::calculate()
{
    if(filelist::instance().currentFile()->bestimmt() < 0)
        return;

    wgv *cW = new wgv(filelist::instance().currentFile());

    connect(cW, SIGNAL(calcFinished()),
                       this, SLOT(calcFinished()));
#if QT_CONFIG(thread)
    cW->start();
#else
    cW->run();
    cW->writeBack();
#endif
}

void MainWindow::autoCalculate()
{
    wgv_tw *tw = filelist::instance().currentFile();
    if(!autoCalcA->isChecked() || !tw || !tw->needsCalculation() || tw->bestimmt() < 0)
        return;
    if(tw->node_n() > 150) // it would block the window: wait for a pause and use a thread
    {
        calcPause->start();
        return;
    }

    const bool nothingShown = (tw->uMax() == 0); // e.g. without loads
    wgv *w = new wgv(tw);
    w->run(); // without a thread, drawing the structure takes longer
    w->writeBack();
    if(nothingShown && tw->uMax() > 0)
        scales->autoScale();
}

void MainWindow::calcFinished()
{
    wgv *cW = dynamic_cast<wgv *>(sender());
    if(!cW)
        return;
    int calculatedTw = -1;
    for(int i = 0; i < filelist::instance().filecount(); i++)
    {
        if(cW->file() == filelist::instance().file(i))
        {
            calculatedTw = i;
            break;
        }
    }
    if(calculatedTw == -1)
        return;

    QString title;
    QString description;

    if(filelist::instance().file(calculatedTw)->isCalculated())
    {
        title.append(tr("successfully calculated!"));
        if(cW->file() == currentTw)
            scales->autoScale();
    }
    else
        title.append(tr("calculation failed!"));
    description = tr("calculation finished");
    description.append(" - " + filelist::instance().filename(calculatedTw));
    showToolTip(calcInfo, calcA, title, description, QKeySequence());
    calcInfoHider->start(4000);
}

void MainWindow::copy()
{
    XmlWriter::toClipboard([](XmlWriter &w)
                           { w.writeSelection(*filelist::instance().currentFile()); });
}

void MainWindow::cut()
{
    copy();
    deleteSelection();
}

void MainWindow::paste()
{
    wgv_tw *tw = new wgv_tw();
    XmlReader reader(tw);
    reader.read(QApplication::clipboard()->text().toUtf8());

#ifndef QT_NO_DEBUG
    QTextStream debugS(stdout);
    debugS << "paste struct" << Qt::endl;
    debugS << "beamcount" << tw->beam_n() << Qt::endl;
    debugS << "nodecount" << tw->node_n() << Qt::endl;
    debugS << "loadcount" << tw->load_n() << Qt::endl;
#endif

    if(tw->node_n() == 0 && tw->load_n() > 0)
    {
        if(!tw->load(0).isOnBeam())
            viewPortSettings::instance().setClipBoard(Colin::pasteLoadRequestNode);
        else
            viewPortSettings::instance().setClipBoard(Colin::pasteLoadRequestBeam);
        viewport::setToPaste(tw);
    }
    else if(tw->node_n() == 0)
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
    XmlWriter::toClipboard([=](XmlWriter &w)
                           { w.writeSelection(*filelist::instance().currentFile(), p); });
    if(removeSelectionAfterCopy)
        deleteSelection();
}

void MainWindow::delLib()
{
    while(LIB.mats_n() > 0)
    {
        LIB.removeMat(0);
    }
    while(LIB.profiles_n() > 0)
    {
        LIB.removeProfile(0);
    }
}

void MainWindow::activateLibDelButton()
{
    if(filelist::instance().filecount() > 0)
        newWidget->libB->setDisabled(true);
    else
        newWidget->libB->setDisabled(false);
}

void MainWindow::print()
{
    structPrinter printer(filelist::instance().currentFile());
    QPrintDialog *dia = new QPrintDialog(&printer, this);
    dia->exec();
    printer.print();
}

void MainWindow::zoomIn()
{
    wgv_tw *t = filelist::instance().currentFile();
    for(int i = 0; i < 4; i++)
    {
        t->view(i).scale(1.4,
                         1.4);
    }
    this->centralWidget->repaintyourChildren();
}

void MainWindow::zoomOut()
{
    wgv_tw *t = filelist::instance().currentFile();
    for(int i = 0; i < 4; i++)
    {
        t->view(i).scale(1. / 1.4,
                         1. / 1.4);
    }
    this->centralWidget->repaintyourChildren();
}
