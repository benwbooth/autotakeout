import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Interactive prompt sheet raised whenever autotakeout.py needs user input
// (Google re-auth password with one-click Latch integration, browser login
// confirmation, or yes/no confirmation).
Sheet {
    id: sh
    property var win
    property var promptData: ({})
    property bool revealSecret: false
    property bool latchOpened: false
    property string initialClip: ""
    property bool clipReadyFromLatch: false

    readonly property string kind: (promptData && promptData.kind) ? promptData.kind : ""
    readonly property bool isGooglePassword: kind === "password" && ((promptData.title || "").toLowerCase().indexOf("google") >= 0)

    title: (promptData && promptData.title) ? promptData.title : "Input Required"
    message: (promptData && promptData.message) ? promptData.message : ""
    width: Math.min(parent ? parent.width - 40 : 540, Math.round(500 * Theme.pt))
    closePolicy: Popup.NoAutoClose

    function openPrompt(data) {
        promptData = data || {}
        revealSecret = false
        latchOpened = false
        clipReadyFromLatch = false
        inputField.text = (promptData.kind === "text") ? (promptData.default || "") : ""
        open()
        if (promptData.kind === "password" || promptData.kind === "text") {
            Qt.callLater(() => inputField.forceActiveFocus())
        }
    }

    function submitValue(val) {
        clipPoll.stop()
        sh.win.at.respondPrompt(val)
        inputField.text = ""
        close()
    }

    function openLatchForPassword() {
        initialClip = sh.win.at.clipboardText()
        latchOpened = true
        clipReadyFromLatch = false
        clipPoll.start()
        sh.win.openLatch("")
    }

    function autotypeFromLatch() {
        inputField.forceActiveFocus()
        Qt.callLater(() => sh.win.openLatch("google"))
    }

    function pasteFromClipboard(andSubmit) {
        const clip = sh.win.at.clipboardText()
        if (!clip || clip.length === 0) {
            sh.win.toast.show("Clipboard is empty — copy your password in Latch first", [], true)
            return
        }
        if (andSubmit) {
            submitValue(clip)
        } else {
            inputField.text = clip
            inputField.forceActiveFocus()
        }
    }

    Timer {
        id: clipPoll
        interval: 600
        repeat: true
        running: false
        onTriggered: {
            if (!sh.visible) { stop(); return }
            const cur = sh.win.at.clipboardText()
            if (cur && cur.length > 0 && cur !== sh.initialClip) {
                sh.clipReadyFromLatch = true
            }
        }
    }

    ColumnLayout {
        width: parent.width
        spacing: 12

        // Latch quick-fetch card for Google password prompts
        Rectangle {
            visible: sh.isGooglePassword && sh.win.latchAvailable === true
            Layout.fillWidth: true
            implicitHeight: latchCol.implicitHeight + 22
            radius: Theme.glassRadius
            color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, Theme.dark ? 0.14 : 0.10)
            border.color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.45)

            ColumnLayout {
                id: latchCol
                anchors.fill: parent
                anchors.margins: 12
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    GIcon { name: Theme.glyph("system-lock-screen|security-high|changes-prevent"); size: 20; tint: Theme.accent }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 1
                        GLabel { text: "Get Google Password from Latch"; font.weight: Font.DemiBold }
                        GLabel {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideNone
                            font.pixelSize: Theme.small
                            color: Theme.fgSecondary
                            text: sh.clipReadyFromLatch
                                  ? "Password detected on clipboard from Latch — click Use Copied Password to continue."
                                  : sh.latchOpened
                                    ? "Unlock Latch and copy your Google password; this prompt will detect it automatically."
                                    : "Open Latch to copy your Google password, or launch Quick Auto-Type so you don't have to type it."
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    PushButton {
                        text: sh.clipReadyFromLatch ? "Use Copied Password" : "Open Latch"
                        primary: true
                        onClicked: sh.clipReadyFromLatch ? sh.pasteFromClipboard(true) : sh.openLatchForPassword()
                    }
                    PushButton {
                        text: "Latch Auto-Type (Google)"
                        tip: "Focus the password field and open Latch's Quick Auto-Type picker (press Ctrl+P for password only)"
                        onClicked: sh.autotypeFromLatch()
                    }
                    PushButton {
                        visible: sh.latchOpened && !sh.clipReadyFromLatch
                        text: "Paste & Continue"
                        onClicked: sh.pasteFromClipboard(true)
                    }
                }
            }
        }

        // Text / password input field
        RowLayout {
            visible: sh.kind === "password" || sh.kind === "text"
            Layout.fillWidth: true
            spacing: 6
            GField {
                id: inputField
                Layout.fillWidth: true
                echoMode: (sh.kind === "password" && !sh.revealSecret) ? TextInput.Password : TextInput.Normal
                placeholderText: sh.kind === "password" ? "Paste or enter password (never stored)" : "Enter value…"
                Keys.onReturnPressed: if (text.length > 0) sh.submitValue(text)
            }
            GButton {
                visible: sh.kind === "password"
                iconName: sh.revealSecret ? "view-hidden|visibility-off" : "view-visible|visibility"
                tip: sh.revealSecret ? "Hide password" : "Show password"
                onClicked: sh.revealSecret = !sh.revealSecret
            }
            GButton {
                visible: sh.kind === "password"
                iconName: "edit-paste"
                tip: "Paste from clipboard"
                onClicked: sh.pasteFromClipboard(false)
            }
        }

        // Action buttons row
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            PushButton {
                text: "Stop Run"
                destructive: true
                tip: "Cancel this prompt and stop the running operation"
                onClicked: {
                    clipPoll.stop()
                    inputField.text = ""
                    sh.close()
                    sh.win.stopRun()
                }
            }
            Item { Layout.fillWidth: true }
            PushButton {
                visible: sh.kind === "yes_no"
                text: "No"
                onClicked: sh.submitValue("no")
            }
            PushButton {
                visible: sh.kind === "yes_no"
                text: "Yes"
                primary: true
                onClicked: sh.submitValue("yes")
            }
            PushButton {
                visible: sh.kind === "enter"
                text: "Continue"
                primary: true
                onClicked: sh.submitValue("")
            }
            PushButton {
                visible: sh.kind === "password" || sh.kind === "text"
                text: "Submit"
                primary: !(sh.isGooglePassword && sh.win.latchAvailable && inputField.text.length === 0)
                enabled: inputField.text.length > 0
                onClicked: sh.submitValue(inputField.text)
            }
        }
    }
}
