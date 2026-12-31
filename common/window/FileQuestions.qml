// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

import QtCore
import QtQuick
import QtQuick.Dialogs
import Common

// Opens, saves and closes files, with all questions about them
Item {
    id: questions

    required property Program program
    signal quitWanted

    readonly property bool isInBrowser: Qt.platform.os === "wasm" // it can only download, every download gets a name
    property ProgramFile asked    // gets a name
    property var afterSave: null  // what goes on then, not if the user cancels
    property bool mayQuit: false

    function open() { openDialog.open() }
    function save(file) {
        if (isInBrowser || !file.path)
            saveAs(file)
        else
            goOn(program.save(file))
    }
    function saveAs(file) {
        asked = file
        nameDialog.text = file.name
        saveDialog.selectedFile = saveDialog.currentFolder + "/" + encodeURIComponent(file.name)
        if (isInBrowser)
            nameDialog.open()
        else
            saveDialog.open()
    }
    function saveTo(url) { goOn(program.save(asked, url)) }
    function goOn(isSaved) {
        const next = afterSave
        afterSave = null
        if (isSaved && next)
            next()
    }
    function saveAll(files, then) { // one after the other
        if (!files.length)
            return then()
        afterSave = () => saveAll(files.slice(1), then)
        save(files[0])
    }

    function closeTab(tab, file) { // without a file it is another page
        OpenFields.write()
        if (!file?.isChanged)
            return program.removeTab(tab)
        closeQuestion.file = file
        closeQuestion.tab = tab
        closeQuestion.open()
    }
    // asks if something is not saved
    function canQuit() {
        OpenFields.write()
        const changed = program.changedFiles()
        if (mayQuit || !changed.length)
            return true
        quitDialog.files = changed
        quitDialog.open()
        return false
    }

    QuitDialog {
        id: quitDialog
        onChosen: files => questions.saveAll(files, () => { questions.mayQuit = true; questions.quitWanted() })
    }
    MessageDialog {
        id: closeQuestion
        property ProgramFile file
        property int tab
        text: qsTr("The file \"%1\" has been modified.").arg(file?.name ?? "")
        informativeText: qsTr("Do you want to save your changes?")
        buttons: MessageDialog.Save | MessageDialog.Discard | MessageDialog.Cancel
        onButtonClicked: (button, role) => {
            if (button === MessageDialog.Save)
                questions.saveAll([file], () => questions.program.removeTab(tab))
            else if (button === MessageDialog.Discard)
                questions.program.removeTab(tab)
        }
    }
    FileDialog {
        id: openDialog
        nameFilters: [questions.program.kind + " (*" + questions.program.suffix + ")"]
        onAccepted: questions.program.open(selectedFile)
    }
    FileDialog {
        id: saveDialog
        fileMode: FileDialog.SaveFile
        defaultSuffix: questions.program.suffix.slice(1)
        nameFilters: openDialog.nameFilters
        currentFolder: StandardPaths.writableLocation(StandardPaths.HomeLocation)
        onAccepted: questions.saveTo(selectedFile)
        onRejected: questions.afterSave = null
    }
    QuestionDialog { // for the name of the download, the browser chooses the folder
        id: nameDialog
        title: qsTr("save file")
        question: qsTr("file name")
        onAccepted: {
            const name = text.endsWith(questions.program.suffix) ? text : text + questions.program.suffix
            questions.saveTo(StandardPaths.writableLocation(StandardPaths.HomeLocation) + "/" + name)
        }
        onRejected: questions.afterSave = null
    }
    MessageDialog { id: message; title: questions.program.name }
    Connections {
        target: questions.program
        function onFailed(text) {
            message.text = text
            message.open()
        }
    }
}
