// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "notebook.h"
#include "resulttables.h"
#include "unitsettings.h"
#include "xmlreader.h"
#include "xmlwriter.h"

#include <QTimer>
#include <algorithm>

MainWindow::MainWindow(QWidget *parent) : // TODO: replace "calc" with a tab icon
    filesWindow("Colin", colinIcons::svgIcon("node"), colinIcons::svgIcon("calc"), tr("structures"), ".colin", parent)
{
    init();
    initActions();
    initMenu();
    initToolBar();
    start(new sWidget(this)); // it shows all the actions
}

void MainWindow::init()
{
    setWindowIcon(svgIcons::windowIcon("node"));

    libraryWidget = new libWidget(this);
    libraryWidget->setWindowTitle(tr("library"));
    stack->addWidget(libraryWidget);
    connect(libraryWidget, &libWidget::deleteUnused, this, [this]
            { LIB.keepOnly(recentFiles); });

    calcPause = new QTimer(this);
    calcPause->setSingleShot(true);
    calcPause->setInterval(300);

    connect(calcPause, &QTimer::timeout, this, [this]
            { recalculate(currentFile()->isSecondOrder()); });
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

/* The menus and the toolbars show them, see initMenu() and initToolBar() */
void MainWindow::initActions()
{
    const colinIcons &icons = colinIcons::instance();
    const QIcon none;
    QAction *a;

    newAction("library", tr("library"), svgIcons::svgIcon("prof"), QKeySequence(tr("Ctrl+Space", "action | library")), false, this, [this]
              { showPage(libraryWidget); });

    // clipboard
    a = newAction("copy", tr("copy"), svgIcons::svgIcon("copy"), QKeySequence::Copy, true, this, &MainWindow::copy);
    a->setWhatsThis(tr("Copy the selection to the clipboard."));
    newAction("copybase", tr("copy with base point"), svgIcons::svgIcon("copy"), QKeySequence(tr("Ctrl+Shift+C", "action | copy with base point")), true, this, qOverload<>(&MainWindow::copyBase));
    a = newAction("cut", tr("cut"), svgIcons::svgIcon("cut"), QKeySequence::Cut, true, this, &MainWindow::cut);
    a->setWhatsThis(tr("Move the selection to the clipboard."));
    newAction("cutbase", tr("cut with base point"), svgIcons::svgIcon("cut"), QKeySequence(tr("Ctrl+Shift+X", "action | cut with base point")), true, this, &MainWindow::cutBase);
    a = newAction("paste", tr("paste"), svgIcons::svgIcon("paste"), QKeySequence::Paste, true, this, &MainWindow::paste);
    a->setWhatsThis(tr("Paste from the clipboard. Click in the drawing to choose the position."));

    // selection
    newAction("selectall", tr("select all"), none, QKeySequence::SelectAll, true, this, &MainWindow::selectAll);
    newAction("invert", tr("invert selection"), none, QKeySequence(tr("Ctrl+I", "action | invert selection")), true, this, &MainWindow::invertSelection);
    newAction("deselect", tr("deselect all"), none, QKeySequence(tr("Ctrl+Shift+A", "action | deselect")), true, this, &MainWindow::deselectAll);
    newAction("delete", tr("delete"), none, QKeySequence::Delete, true, this, [this]
              { page->tree()->deleteSelection(); });

    // tools, one of them is always active
    tools = new QActionGroup(this);
    newTool("nodes", tr("nodes"), Colin::drawNode, QKeySequence(tr("Ctrl+K", "Action | drawNode")),
            tr("Click where you want a new node. "
               "On a beam it splits the beam, on a crossing it connects both beams. "
               "Exact coordinates can be entered in the side bar."));
    newTool("beams", tr("beams"), Colin::drawBeam, QKeySequence(tr("Ctrl+F", "Action | drawBeam")),
            tr("Click on the start and on the end, the next beam continues from there until you press Esc. "
               "Where there is no node, a new one is added."));
    newTool("supports", tr("supports"), Colin::drawSupportHV, QKeySequence(tr("Ctrl+B", "Action | drawBearing")),
            tr("Click on a node to support it. "
               "Click on the arrow to choose which directions are locked. "
               "The context menu of the node has the angle and the springs of the support."));
    newTool("hinges", tr("hinges"), Colin::drawJointM, QKeySequence(tr("Ctrl+J", "Action | drawHinge")),
            tr("Click on a beam near its end. In the middle, the beam is split and gets a hinge there. "
               "Click on the arrow to choose which force the hinge does not transfer."));
    newTool("loads", tr("loads"), Colin::drawNLoad, QKeySequence(tr("Ctrl+L", "Action | drawLoad")),
            tr("Click on a node or a beam, and then a second time to set the size and the direction. "
               "Click on the arrow for moments, line loads, temperatures and forced displacements."));
    newTool("move", tr("move"), Colin::drawMove, QKeySequence(),
            tr("Drag nodes and loads to move them, or the background to move the view. "
               "The mouse wheel zooms."))
        ->setChecked(true);
    newTool("select", tr("select"), Colin::drawSelec, QKeySequence(tr("Ctrl+D", "action | select")),
            tr("Click on an object or drag a frame around several. "
               "Keep Ctrl pressed to add to the selection. Del deletes it."));
    newTool("zoom", tr("zoom"), Colin::drawZoomRect, QKeySequence(),
            tr("Drag a frame around the area you want to see. "
               "Click on the arrow to zoom in or out with a click instead."));

    connect(tools, &QActionGroup::triggered, this, &MainWindow::actionSelected);

    // view
    a = newAction("zoomall", tr("zoom all"), icons.icon(Colin::drawZoomAll), QKeySequence(tr("Ctrl+E", "action | zoom all")), true, this, &MainWindow::zoomAll);
    a->setWhatsThis(tr("Show the entire structure in all viewports."));
    a = newAction("scaleforces", tr("scale forces"), svgIcons::svgIcon("load_scale"), QKeySequence(), true);
    a->setWhatsThis(tr("Change the size of forces, line loads, moments and deformations in the viewports "
                       "and of the arrows in the results at the mouse. The values stay the same."));
    newAction("fitscales", tr("fit all scales"), icons.icon(Colin::drawZoomAll), QKeySequence(), true);
    newAction("zoomin", tr("zoom in"), icons.icon(Colin::drawZoomIn), QKeySequence::ZoomIn, true, this, &MainWindow::zoomIn);
    newAction("zoomout", tr("zoom out"), icons.icon(Colin::drawZoomOut), QKeySequence::ZoomOut, true, this, &MainWindow::zoomOut);
    a = newAction("snap", tr("snap"), svgIcons::svgIcon("magnet"), QKeySequence(tr("Ctrl+U", "action | snap on-off")), true);
    a->setCheckable(true);
    a->setChecked(true);
    a->setWhatsThis(tr("The mouse snaps to objects, to the grid and to orthogonal directions. "
                       "Click on the arrow to choose to what, and from how far away."));
    a = newAction("view", tr("viewports"), svgIcons::svgIcon("windows"), QKeySequence(), true);
    a->setWhatsThis(tr("Choose the visible viewports. Each one can show different loads and results."));
    newAction("allviews", tr("show all viewports"), icons.icon(Colin::drawZoomAll), QKeySequence(), true, this, [this]
              { page->viewports()->showAll(); });

    // calculation
    a = newAction("calculate", tr("calculate"), svgIcons::svgIcon("calc"), QKeySequence(tr("Ctrl+R", "action | calculate")), true, this, &MainWindow::calculate);
    a->setWhatsThis(tr("Calculate the support reactions, the internal forces and the displacements. "
                       "The side bar shows all steps of the calculation. "
                       "Second-order theory, below the arrow, is a single step with the normal forces of first-order theory and without imperfections."));
    autoCalcA = newAction("autocalculate", tr("calculate after every change"), svgIcons::svgIcon("autocalc"), QKeySequence(), true);
    autoCalcA->setCheckable(true);
    connect(autoCalcA, &QAction::triggered, this, [this](bool on)
            {
                page->autoCalculate = on;
                autoCalculate(); });
    autoCalcA->setWhatsThis(tr("Keep the results up to date while you change the structure. Each file has its own setting."));

    firstOrderA = newAction("firstorder", tr("first-order theory"), svgIcons::svgIcon("first_order"), QKeySequence(), true);
    secondOrderA = newAction("secondorder", tr("second-order theory"), svgIcons::svgIcon("second_order"), QKeySequence(), true);
    QActionGroup *theories = new QActionGroup(this);
    for(QAction *theory : {firstOrderA, secondOrderA})
    {
        theory->setCheckable(true);
        theories->addAction(theory);
    }
    connect(theories, &QActionGroup::triggered, this, [this](QAction *theory)
            { page->doc()->structure()->setSecondOrder(theory == secondOrderA); });

    newAction("copyresults", tr("copy results"), none, QKeySequence(), true, this, &MainWindow::copyResults);

    action("tree")->setWhatsThis(tr("Show or hide the list of all nodes, beams and loads, and the steps of the calculation."));
}

void MainWindow::initMenu()
{
    newFileMenu({"", "save", "saveas", "", "closetab", "quit"});
    newMenu(tr("&edit", "menu | editmenu, keep the \"&\""), {"undo", "redo", "", "copy", "copybase", "cut", "cutbase", "paste", "",
                                                             "selectall", "invert", "deselect", "", "delete", "", "library", "settings"});
    newMenu(tr("&view", "menu | viewmenu, keep the \"&\""), {"zoomall", "zoomin", "zoomout", "", "snap", "", "tree", "allviews", "fullscreen"});
    newMenu(tr("&calculation", "menu | calculationmenu, keep the \"&\""), {"calculate", "autocalculate", "", "firstorder", "secondorder", "", "copyresults"});

    QMenu *aboutm = newMenu(tr("&about", "menu | aboutmenu, keep the \"&\""), {});
    aboutm->addAction("Colin", this, &MainWindow::aboutMe);
    aboutm->addAction("Qt", qApp, &QApplication::aboutQt);
}

// The button of the toolbar shows and starts the last used tool of the panel.
// family: is always part of the tool, even if all switches are off
void MainWindow::newToolPanel(const QString &id, const toolPanel::Mode &mode,
                              const QList<QPair<Colin::Action, QString>> &members, const int &family)
{
    QAction *a = action(id);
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
    QAction *a = action("snap");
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
    newToolBar("drawbar", tr("draw"), {"tree", "", "nodes", "beams", "supports", "hinges", "loads", ""});
    newToolBar("undobar", tr("undo"), {"undo", "redo", ""});
    newToolBar("clipboardbar", tr("clipboard"), {"copy", "cut", "paste", ""});
    newToolBar("viewbar", tr("view"), {"move", "select", "", "zoomall", "zoom", "scaleforces"});
    newToolBar("calculatebar", tr("calculate"), {"calculate", "autocalculate", "", "snap", "view"});

    moveToTheRight("calculate");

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
    scales->addButton(action("fitscales"));
    connect(action("fitscales"), &QAction::triggered, scales, &scalePanel::fitAll);
    addPanel("scaleforces", scales, QToolButton::InstantPopup);
    views = new viewPanel({action("allviews"), action("fullscreen")}, this);
    addPanel("view", views, QToolButton::InstantPopup);
    dropDown *theory = new dropDown(this);
    theory->addButton(firstOrderA);
    theory->addButton(secondOrderA);
    addPanel("calculate", theory, QToolButton::MenuButtonPopup);
}

bool MainWindow::cancelStarted()
{
    const bool isMoving = currentFile()->isMoving();
    if(viewPortSettings::instance().toClip() != Colin::noRequest)
        viewport::removeToPaste();
    else if(page->doc()->started()->isStarted() || QApplication::mouseButtons() != Qt::NoButton)
        tools->checkedAction()->trigger(); // starts again
    else
        return false;
    if(isMoving)
        undo.undo(); // the object goes back
    return true;
}

Structure *MainWindow::currentFile() const
{
    return showsFile() ? page->doc()->structure() : nullptr;
}

void MainWindow::prepare(filePage *file)
{
    connect(file->viewports(), &cWidget::basePoint, this, qOverload<const QPointF &>(&MainWindow::copyBase));
    // queued: after the change, but before it is drawn
    connect(file->doc()->structure(), &Structure::outdated, this, &MainWindow::autoCalculate, Qt::QueuedConnection);
    connect(file->doc()->structure(), &Structure::changedSecondOrder, this, [this] // also by undo
            {
                showTheory();
                recalculate(true); });
}

void MainWindow::showTheory()
{
    (page->doc()->structure()->isSecondOrder() ? secondOrderA : firstOrderA)->setChecked(true);
}

void MainWindow::showsOther()
{
    autoCalcA->setChecked(page->autoCalculate);
    showTheory();
    views->setViewports(page->viewports());
    scales->setTw(currentFile());
    libraryWidget->setRemovable(std::all_of(files.begin(), files.end(), [](filePage *p)
                                            { return p->doc()->isNew(); }));
    calcPause->stop();
    QMetaObject::invokeMethod(this, &MainWindow::autoCalculate, Qt::QueuedConnection);
}

void MainWindow::actionSelected(QAction *a)
{
    bool hasEnum;
    for(filePage *p : files)
        p->doc()->started()->finish();
    const Colin::Action cA = static_cast<Colin::Action>(a->data().toInt(&hasEnum));
    if(hasEnum)
    {
        viewPortSettings::instance().setCurrentAction(cA);
    }
}

void MainWindow::opened()
{
    scales->fitAll();
    zoomAll();
}

void MainWindow::saveSettings() const
{
    filesWindow::saveSettings();
    LIB.saveSettings();
    viewPortSettings::instance().saveSettings();
    catcher::instance().saveSettings();
    unitSettings::instance().saveSettings();
}

void MainWindow::aboutMe()
{
    QMessageBox::about(this, tr("about Colin"),
                       tr("Colin\n"

                          "Named after Colin from \"Mostly Harmless\" by Douglas Adams.\n\n"
#ifndef QT_NO_DEBUG
                          "WARNING: this is the DEBUG build!\n\n"
#endif
                          "Copyright (C) 2011-2026 Matthias Rauter (matthias@rauter.it)\n\n"

                          "This program is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License "
                          "as published by the Free Software Foundation; either version 3 of the License, or (at your option) any later version.\n\n"

                          "This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty "
                          "of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.\n\n"

                          "You should have received a copy of the GNU General Public License along with this program; if not, see http://www.gnu.org/licenses/."));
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

// the results are written back when the thread is finished, a short one before the window is drawn again
static void startThread(Solver *w, const bool &isShort)
{
#if QT_CONFIG(thread)
    w->start();
    if(isShort && w->wait(10))                                   // ms, it can take longer than expected
        QCoreApplication::sendPostedEvents(w, QEvent::MetaCall); // writeBack()
#else
    w->run();
    w->writeBack();
#endif
}

static void showFinished(newsLabel *news, const Structure &tw)
{
    if(!tw.isCalculated())
        news->showNews(MainWindow::tr("calculation failed"), "error");
    else if(tw.isSecondOrder())
        news->showNews(MainWindow::tr("calculation finished, critical load factor %1").arg("<i>α</i><sub>cr</sub> " + (std::isfinite(tw.alphaCr()) ? "= " + notebook::number(tw.alphaCr()) : QString("> %1").arg(Steps::maxAlphaCr))));
    else
        news->showNews(MainWindow::tr("calculation finished"));
}

void MainWindow::calculate()
{
    Structure *tw = currentFile();
    newsLabel *news = page->news();
    Solver *w = newSolver(tw);
    connect(w, &Solver::calcFinished, news, [=, this]
            {
                if(tw->isCalculated() && tw == currentFile())
                    scales->autoScale();
                showFinished(news, *tw); });
    startThread(w, false);
}

void MainWindow::autoCalculate()
{
    calcPause->stop();
    Structure *tw = currentFile();
    if(!autoCalcA->isChecked() || !tw || !tw->needsCalculation())
        return;
    if(tw->isSlow())
        calcPause->start(); // wait for a pause
    else
        recalculate(tw->isSecondOrder());
}

// the scales only change if there were no results to see before
void MainWindow::recalculate(const bool &withMessage)
{
    Structure *tw = currentFile();
    newsLabel *news = page->news();
    const bool nothingShown = !tw->hasDeformation(); // e.g. without loads
    Solver *w = newSolver(tw);
    connect(w, &Solver::calcFinished, news, [=, this]
            {
                if(nothingShown && tw == currentFile() && tw->hasDeformation())
                    scales->autoScale();
                if(withMessage && tw->beam_n() > 0 && tw->indeterminacy() >= 0) // not after every click while it is drawn
                    showFinished(news, *tw); });
    startThread(w, !tw->isSlow());
}

void MainWindow::copyResults()
{
    if(currentFile()->activeResults().isEmpty())
    {
        page->news()->showNews(tr("there are no results to copy"), "error");
        return;
    }
    QApplication::clipboard()->setMimeData(resultTables(*currentFile()));
    page->news()->showNews(tr("results copied"));
}

static void copySelection(const Structure &tw, const std::optional<QPointF> &base = {})
{
    if(tw.isSelectionEmpty())
        return;
    QByteArray xml;
    XmlWriter(&xml).writeSelection(tw, base);
    XmlWriter::toClipboard(xml);
}

void MainWindow::copy()
{
    copySelection(*currentFile());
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
        for(const int i : reader.crossSections()) // copied in Colin-cs
            page->news()->showNews(tr("cross section \"%1\" is in the library").arg(LIB.crossSection(i).name().toHtmlEscaped()));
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
