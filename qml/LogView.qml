import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Live terminal-style output stream from autotakeout.py.
Item {
    id: lv
    property var win
    property bool autoScroll: true

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 20
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                GLabel {
                    text: "Live Output"
                    font.pixelSize: Theme.large
                    font.weight: Font.DemiBold
                }
                GLabel {
                    font.pixelSize: Theme.small
                    color: Theme.fgSecondary
                    text: lv.win.runState.active
                          ? (lv.win.runState.phase_detail || lv.win.runState.label || "Running…")
                          : (lv.win.runState.exit_status ? ("Last status: " + lv.win.runState.exit_status) : "No active run")
                }
            }
            GCheck {
                text: "Auto-scroll"
                checked: lv.autoScroll
                onToggled: lv.autoScroll = checked
            }
            PushButton {
                visible: lv.win.runState.waiting_email === true
                text: "Check Gmail Now"
                primary: true
                onClicked: lv.win.checkGmailNow()
            }
            PushButton {
                text: "Copy Log"
                enabled: lv.win.at.logText.length > 0
                onClicked: {
                    lv.win.at.copyText(lv.win.at.logText)
                    lv.win.toast.show("Copied log to clipboard")
                }
            }
            PushButton {
                text: "Clear"
                enabled: lv.win.at.logText.length > 0
                onClicked: lv.win.api("clear_log", {}, () => {})
            }
            PushButton {
                visible: lv.win.runState.active === true
                text: "Stop"
                destructive: true
                onClicked: lv.win.stopRun()
            }
            PushButton {
                visible: !lv.win.runState.active
                text: "Start Takeout Run"
                primary: true
                onClicked: lv.win.startTakeout({})
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: Theme.glassRadius
            color: Theme.dark ? "#151517" : "#f5f5f7"
            border.color: Theme.separator

            Flickable {
                id: logFlick
                anchors.fill: parent
                anchors.margins: 12
                contentWidth: width
                contentHeight: logArea.implicitHeight + 16
                clip: true
                ScrollBar.vertical: GScrollBar {}
                KineticWheel { flickable: logFlick }

                TextEdit {
                    id: logArea
                    width: logFlick.width - 10
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.WrapAnywhere
                    renderType: Text.NativeRendering
                    font.family: Theme.mono
                    font.pixelSize: Theme.small
                    color: Theme.fg
                    selectionColor: Theme.accent
                    selectedTextColor: Theme.accentText
                    text: lv.win.at.logText || "Ready. Click \"Start Takeout Run\" to begin watching Gmail and downloading your Google Takeout archives."
                    onTextChanged: {
                        if (lv.autoScroll) {
                            Qt.callLater(() => {
                                logFlick.contentY = Math.max(0, logFlick.contentHeight - logFlick.height)
                            })
                        }
                    }
                }
            }
        }
    }
}
