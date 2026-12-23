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
#include "xmlreader.h"
#include "xmlwriter.h"

#include <QTimer>
#include <QPrintDialog>
#include <QPrinter>
#include <QScreen>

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

    filelist::instance().newFile();
    autoOpen();
}

MainWindow::~MainWindow()
{
}

void MainWindow::init()
{
    currentTw = NULL;
    page = NULL;

    QIcon wIcon;
    wIcon.addPixmap(colinIcons::pixmap("node", false, 32));
    wIcon.addPixmap(colinIcons::pixmap("node", true, 128));

    setWindowIcon(wIcon);
    setWindowTitle(tr("Colin - 42"));

    cStack = new QStackedWidget(this);
    setCentralWidget(cStack);

    libraryWidget = new libWidget(this);
    cStack->addWidget(libraryWidget);

    calcInfo = new colinToolTip(this);
    calcInfoHider = new QTimer(this);
    calcPause = new QTimer(this);
    calcPause->setSingleShot(true);
    calcPause->setInterval(300);

    connect(calcInfoHider, SIGNAL(timeout()),
                                  calcInfo, SLOT(hide()));
    connect(calcPause, SIGNAL(timeout()),
                              this, SLOT(calculateQuietly()));

    connect(&filelist::instance(), SIGNAL(currentChanged(wgv_tw*)),
                                          this, SLOT(setTw(wgv_tw*)));

    connect(&filelist::instance(), SIGNAL(currentChanged(int)),
                                          this, SLOT(setCWidget(int)));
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

/* All actions of the main window. The menus and the toolbar only show them,
 * see initMenu() and initToolBar(). The text of "What's this" is the
 * description in the tooltip of the toolbar, see launchToolTip() */
void MainWindow::initActions()
{
    const colinIcons &icons = colinIcons::instance();
    const QIcon none;
    QAction *a;

    // files and tabs
    newAction("new", tr("new"), none, QKeySequence::New, false,
              &filelist::instance(), SLOT(newFile()));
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
    newAction("library", tr("library"), icons.icon(Colin::Profile), QKeySequence(), false,
              &filelist::instance(), SLOT(showLibrary()));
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
    a = newAction("editintree", tr("edit in the tree"), none, QKeySequence(Qt::Key_F2), true);
    connect(a, &QAction::triggered, this, [this]
            {
                treeA->setChecked(true);
                page->tree()->editSelection(); });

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
    a->setWhatsThis(tr("Adjusts the scaling of all viewports so you can see the entire structure."));
    a = newAction("scaleforces", tr("scale forces"), icons.icon(Colin::ScaleForces), QKeySequence(), true);
    a->setWhatsThis(tr("The size of forces, line loads, moments and deformations in the viewports "
                       "and of the arrows in the results at the mouse."));
    newAction("fitscales", tr("fit all scales"), icons.icon(Colin::drawZoomAll), QKeySequence(), true);
    newAction("zoomin", tr("zoom in"), icons.icon(Colin::drawZoomIn), QKeySequence::ZoomIn, true, this, SLOT(zoomIn()));
    newAction("zoomout", tr("zoom out"), icons.icon(Colin::drawZoomOut), QKeySequence::ZoomOut, true, this, SLOT(zoomOut()));
    a = newAction("snap", tr("snap"), icons.icon(Colin::Snap), QKeySequence(tr("Ctrl+U", "action | snap on-off")), true);
    a->setCheckable(true);
    a->setChecked(true);
    a->setWhatsThis(tr("object-, grid- and orthogonalsnap. "
                       "Click on the arrow for more options."));
    a = newAction("view", tr("viewports"), icons.icon(Colin::Windows), QKeySequence(), true);
    a->setWhatsThis(tr("adjust viewports."));
    a = newAction("allviews", tr("show all viewports"), icons.icon(Colin::drawZoomAll), QKeySequence(), true);
    connect(a, &QAction::triggered, this, [this]
            { page->viewports()->showAll(); });
    fullScreenA = newAction("fullscreen", tr("full screen"), none, QKeySequence(Qt::Key_F11), false);
    fullScreenA->setCheckable(true);
    connect(fullScreenA, SIGNAL(toggled(bool)),
                                this, SLOT(fullScreen(bool)));

    // calculation
    calcA = newAction("calculate", tr("calculate"), icons.icon(Colin::Calculate), QKeySequence(tr("Ctrl+R", "action | calculate")), true,
                      this, SLOT(calculate()));
    calcA->setWhatsThis(tr("ben thinks this is self-explanatory!"));
    autoCalcA = newAction("autocalculate", tr("calculate after every change"), icons.icon(Colin::AutoCalculate), QKeySequence(), true);
    autoCalcA->setCheckable(true);
    connect(autoCalcA, &QAction::triggered, this, [this](bool on)
            {
                page->autoCalculate = on;
                autoCalculate(); });
    autoCalcA->setWhatsThis(tr("keeps the results up to date while you change the structure. Each file has its own setting."));

    treeA = newAction("tree", tr("tree structure"), icons.icon(Colin::SideBar), QKeySequence(), true);
    treeA->setCheckable(true);
    const bool hasSpace = screen()->availableSize().width() > 600; // no phone
    treeA->setChecked(QSettings("clazzes.org", "Colin").value("MainWindow/tree", hasSpace).toBool());
    treeA->setWhatsThis(tr("show or hide the list of all nodes, beams and loads."));
    connect(treeA, &QAction::toggled, this, [this](bool on)
            { page->tree()->setVisible(on); });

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
    QMenu *filem = new QMenu(tr("&file", "menu | filemenu(don't remve the \"&\""), this);
    showActions(filem, {"new", "open"});
    QMenu *recentm = filem->addMenu(tr("open recent"));
    connect(filem, &QMenu::aboutToShow, recentm, [=, this]
            {
                recentm->clear();
                for(const QString &file : filelist::instance().recentFiles())
                    recentm->addAction(QString(file).replace("&", "&&"), this,
                                       [=, this] { openFile(file, this); });
                recentm->setEnabled(!recentm->isEmpty()); });
    showActions(filem, {"", "print", "", "save", "saveas", "", "closetab", "quit"});
    menuBar()->addMenu(filem);

    QMenu *editm = new QMenu(tr("&edit", "menu | editmenu(don't remve the \"&\""), this);
    showActions(editm, {"undo", "redo", "", "copy", "copybase", "cut", "cutbase", "paste", "",
                        "selectall", "invert", "deselect", "", "delete", "", "calculate", "autocalculate", "", "library", "settings"});
    menuBar()->addMenu(editm);

    QMenu *viewm = new QMenu(tr("&view", "menu | viewmenu(don't remve the \"&\""), this);
    showActions(viewm, {"zoomall", "zoomin", "zoomout", "", "snap", "", "tree", "allviews", "fullscreen"});
    menuBar()->addMenu(viewm);

    QMenu *aboutm = new QMenu(tr("&about", "menu | aboutmenu(don't remve the \"&\""), this);
    aboutm->addAction("Colin", this, SLOT(aboutMe()));
    aboutm->addAction("Qt", this, SLOT(aboutQt()));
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
        connect(a, SIGNAL(hovered()),
                          this, SLOT(launchToolTip()));
    }

    connect(bar, SIGNAL(actionTriggered(QAction*)),
                        toolBarTip, SLOT(hide()));

    connect(bar, SIGNAL(mouseLeft()),
                        toolBarTip, SLOT(hide()));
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
    scales->addButton(scS.action("fitscales"));
    connect(scS.action("fitscales"), &QAction::triggered, scales, &scalePanel::fitAll);
    addPanel("scaleforces", scales, QToolButton::InstantPopup);
    views = new viewPanel({scS.action("allviews"), scS.action("fullscreen")}, this);
    addPanel("view", views, QToolButton::InstantPopup);

    // tabs of the open files
    tab = new cTabBar(this);
    tab->setMovable(false);
    tab->setAllowedAreas(Qt::BottomToolBarArea | Qt::TopToolBarArea);
    addToolBar(Qt::BottomToolBarArea, tab);

    tab->setObjectName("tabbar");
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
        if(viewPortSettings::instance().toClip() != Colin::noRequest)
        {
            viewport::removeToPaste();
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
                page->viewports()->repaintyourChildren();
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
                page->viewports()->repaintyourChildren();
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
                page->viewports()->repaintyourChildren();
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
    shortcutSettings::instance().hasFile(tw == 0 ? false : true);
    currentTw = tw;
    if(page && page->isVisible()) // the last file, its page has no valid layout before it is shown
        page->saveLayout();
    if(tw)
        showFile(tw);

    calcPause->stop();
    // queued: after the change, but before it is drawn
    if(tw)
        connect(tw, SIGNAL(outdated()),
                           this, SLOT(autoCalculate()), Qt::ConnectionType(Qt::QueuedConnection | Qt::UniqueConnection));
    QMetaObject::invokeMethod(this, &MainWindow::autoCalculate, Qt::QueuedConnection);
}

void MainWindow::showFile(wgv_tw *tw)
{
    page = pages.value(tw);
    if(!page)
    {
        page = new filePage(tw, autoCalcA->isChecked(), this); // like the file before
        pages.insert(tw, page);
        cStack->addWidget(page);
        connect(page->viewports(), SIGNAL(basePoint(QPointF)),
                                   this, SLOT(copyBase(QPointF)));
        connect(tw, &QObject::destroyed, this, [=, this]
                { pages.take(tw)->deleteLater(); });
    }
    page->loadLayout();
    page->tree()->setVisible(treeA->isChecked());
    autoCalcA->setChecked(page->autoCalculate);
    views->setViewports(page->viewports());
    cStack->setCurrentWidget(page);
}

void MainWindow::closeTab()
{
    closeFile(filelist::instance().currentIndex(), this);
}

void MainWindow::setCWidget(int i)
{
    if(i == filelist::SettingsPage)
    {
        cStack->setCurrentWidget(settingsWidget);
    }
    else if(i == filelist::LibraryPage)
    {
        cStack->setCurrentWidget(libraryWidget);
    }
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
        openFile(fileName, this);
}

void MainWindow::autoOpen()
{
    foreach(QString s, qApp->arguments().mid(1)) // the first one is the program
    {
        const QFileInfo file(s);
        openFile(file.exists() ? file.canonicalFilePath() : s, this);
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
    page->saveLayout();
    settings.setValue("MainWindow/tree", treeA->isChecked());
    settings.setValue("MainWindow/autoCalculate", autoCalcA->isChecked());
}

// below a button of the toolbar
void MainWindow::showToolTip(colinToolTip *tip, QAction *a, const QString &title, const QString &description,
                             const QKeySequence &shortcut)
{
    const QToolButton *button = toolButton(a);
    tip->popup(title, description, a->icon(), shortcut,
               button->mapToGlobal(QPoint(0, button->height())),
               button->mapTo(this, button->rect().center()).x() > width() / 2);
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

void MainWindow::selectAll()
{
    filelist::instance().currentFile()->selectAll();
    page->viewports()->repaintyourChildren();
}

void MainWindow::invertSelection()
{
    filelist::instance().currentFile()->invertSelection();
    page->viewports()->repaintyourChildren();
}

void MainWindow::deselectAll()
{
    filelist::instance().currentFile()->deselectAll();
    page->viewports()->repaintyourChildren();
}

void MainWindow::zoomAll()
{
    page->viewports()->zoomAll(filelist::instance().currentFile()->boundingRect());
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

// the results are written back when the thread is finished
static void startThread(wgv *w)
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
    if(filelist::instance().currentFile()->bestimmt() < 0)
        return;

    wgv *cW = new wgv(filelist::instance().currentFile());

    connect(cW, SIGNAL(calcFinished()),
                       this, SLOT(calcFinished()));
    startThread(cW);
}

static const int maxNodes = 150; // more would block the window, they need a thread

void MainWindow::autoCalculate()
{
    calcPause->stop();
    wgv_tw *tw = filelist::instance().currentFile();
    if(!autoCalcA->isChecked() || !tw || !tw->needsCalculation() || tw->bestimmt() < 0)
        return;
    if(tw->node_n() > maxNodes)
        calcPause->start(); // wait for a pause
    else
        calculateQuietly();
}

// without a message, and the scales only change if there were no results to see before
void MainWindow::calculateQuietly()
{
    wgv_tw *tw = filelist::instance().currentFile();
    const bool nothingShown = (tw->uMax() == 0); // e.g. without loads
    wgv *w = new wgv(tw);
    connect(w, &wgv::calcFinished, this, [=, this]
            {
                if(nothingShown && tw == currentTw && tw->uMax() > 0)
                    scales->autoScale(); });
    if(tw->node_n() > maxNodes)
        startThread(w);
    else
    {
        w->run(); // without a thread, drawing the structure takes longer
        w->writeBack();
    }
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

static void copySelection(const QPointF &base)
{
    const wgv_tw &tw = *filelist::instance().currentFile();
    if(!tw.isSelectionEmpty())
        XmlWriter::toClipboard([&](XmlWriter &w)
                               { w.writeSelection(tw, base); });
}

void MainWindow::copy()
{
    copySelection(QPointF());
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
    copySelection(p);
    if(removeSelectionAfterCopy)
        deleteSelection();
}

void MainWindow::print()
{
    structPrinter printer(filelist::instance().currentFile());
    QPrintDialog dialog(&printer, this);
    if(dialog.exec() == QDialog::Accepted)
        printer.print();
}

void MainWindow::zoomIn()
{
    page->viewports()->zoom(1.4);
}

void MainWindow::zoomOut()
{
    page->viewports()->zoom(1. / 1.4);
}
