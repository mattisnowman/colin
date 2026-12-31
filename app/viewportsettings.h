// Copyright (C) 2011 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef VIEWPORTSETTINGS_H
#define VIEWPORTSETTINGS_H

#include <QString>
#include <QQmlEngine>

#include "colorsettings.h"
#include "colin_namespace.h"

/* The active tool, the colors, and what the viewports show. All files have the same settings */
class viewPortSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(ViewSettings)
    QML_SINGLETON
    Q_PROPERTY(QVariantList results READ results CONSTANT)                  // maps with element, name and explanation
    Q_PROPERTY(QVariantMap colors READ resultColors NOTIFY settingschanged) // of the results, by their name
    Q_PROPERTY(QVariantList parts READ parts CONSTANT)                      // maps with element, icon and explanation
    Q_PROPERTY(QList<int> elements READ allElements NOTIFY settingschanged) // the visible ones of each viewport
    Q_PROPERTY(QList<bool> linked MEMBER links NOTIFY settingschanged)      // the viewports with the same view
    Q_PROPERTY(QColor ink READ ink NOTIFY settingschanged)
    Q_PROPERTY(QFont letterFont READ letterFont NOTIFY settingschanged) // of the results
    Q_PROPERTY(QString combinationIcon READ combinationIcon CONSTANT)
    Q_PROPERTY(bool foundResults MEMBER foundResults NOTIFY settingschanged) // the user has used them once, no hint is needed
    Q_PROPERTY(bool foundViews MEMBER foundViews NOTIFY settingschanged)
public:
    static viewPortSettings &instance()
    {
        static viewPortSettings *const instance = new viewPortSettings();
        return *instance;
    }
    static viewPortSettings *create(QQmlEngine *, QJSEngine *) // for QML
    {
        QJSEngine::setObjectOwnership(&instance(), QJSEngine::CppOwnership);
        return &instance();
    }

    inline const Colin::Action &toDraw() const { return toDraw_; }
    inline const Colin::clipboardAction &toClip() const { return toClip_; }
    colorSettings &colors() { return colors_; }
    const QColor &color(Colin::Color c) const { return colors_.color(int(c)); }
    // for lines and text right on the background
    QColor ink() const { return color(Colin::C_Background).lightness() < 128 ? QColor(235, 235, 235) : QColor(0, 0, 0); }
    const Colin::Elements &elements(const int &i) const { return drawList.at(i); }
    void setElements(const int &id_, const Colin::Elements &e)
    {
        drawList[id_] = e;
        foundResults = true;
        emit settingschanged();
    }
    bool isLinked(const int &i) const { return links.at(i); }
    void setLinked(const int &i, const bool &on)
    {
        links[i] = on;
        emit linkedChanged(i);
        emit settingschanged();
    }

    Colin::Elements wheelMod(const Qt::KeyboardModifiers &mod);

    void setFoundViews()
    {
        foundViews = true;
        emit settingschanged();
    }

    QVariantList results() const;
    QVariantMap resultColors() const;
    QVariantList parts() const;
    QList<int> allElements() const;
    QFont letterFont() const;
    QString combinationIcon() const;
    Q_INVOKABLE void toggle(int view, int element) { setElements(view, elements(view) ^ Colin::Element(element)); }
    Q_INVOKABLE void toggleLink(int view) { setLinked(view, !isLinked(view)); }
    Q_INVOKABLE void startTool(int tool) { setCurrentAction(Colin::Action(tool)); }
    Q_INVOKABLE void askBasePoint(bool cuts) { setClipBoard(cuts ? Colin::cutbasePointRequest : Colin::copybasePointRequest); }
    Q_INVOKABLE QString toolIcon(int tool) const;
    Q_INVOKABLE QString snapIcon(int to) const;
    Q_INVOKABLE QString temperatureIcon(bool isDifference) const;

    void loadSettings();
    void saveSettings();

signals:
    void settingschanged();
    void linkedChanged(int i);
    void currentActionChanged(Colin::Action a);
    void clipBoardActionChanged(Colin::clipboardAction a);

public slots:
    void setCurrentAction(Colin::Action a);
    void setClipBoard(Colin::clipboardAction a);
    void setCtrlMod(const Colin::Elements &e) { CtrlMod = e; }
    void setShiftMod(const Colin::Elements &e) { ShiftMod = e; }

private:
    Q_DISABLE_COPY(viewPortSettings)

    viewPortSettings();

    QList<Colin::Elements> drawList;
    QList<bool> links;
    colorSettings colors_;
    Colin::Action toDraw_;
    Colin::clipboardAction toClip_;
    Colin::Elements CtrlMod;
    Colin::Elements ShiftMod;
    bool foundResults, foundViews;
};

namespace colinForQml // its enums
{
    Q_NAMESPACE
    QML_FOREIGN_NAMESPACE(Colin)
    QML_NAMED_ELEMENT(Draw)
} // namespace colinForQml

#endif // VIEWPORTSETTINGS_H
