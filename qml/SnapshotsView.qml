import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Restic snapshots browser, FUSE mount toggle, Cairn Backup Manager link, verify & prune.
Item {
    id: sv
    property var win
    property bool loading: false
    property bool showAll: false
    property string selectedSnapId: ""

    function loadSnapshots() {
        loading = true
        sv.win.api("list_snapshots", { all: sv.showAll }, () => {
            sv.loading = false
        }, err => {
            sv.loading = false
            sv.win.toast.show(err, [], true)
        })
    }

    onVisibleChanged: {
        if (visible && !sv.win.testing && sv.win.snapshots.length === 0 && !loading && (sv.win.usingCairn || sv.win.envInfo.restic_configured)) {
            loadSnapshots()
        }
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: body.implicitHeight + 36
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: flick }

        ColumnLayout {
            id: body
            x: 24; y: 18
            width: Math.max(360, flick.width - 48)
            spacing: 16

            // Header
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    GLabel {
                        text: "Restic Snapshots"
                        font.pixelSize: Theme.large
                        font.weight: Font.DemiBold
                    }
                    GLabel {
                        Layout.fillWidth: true
                        elide: Text.ElideMiddle
                        font.pixelSize: Theme.small
                        color: Theme.fgSecondary
                        text: sv.win.usingCairn
                              ? ("Cairn · " + (sv.win.cairnInfo.effective_repo_name || sv.win.cairnInfo.effective_repo_id) + "  (" + (sv.win.cairnInfo.effective_repo_uri || "") + ")")
                              : (sv.win.cfg.restic_repo || "Link a Cairn repository or restic repo in Configuration")
                    }
                }
                GCheck {
                    text: "All tags"
                    checked: sv.showAll
                    tip: "Show all snapshots in the repo, not just autotakeout-tagged ones"
                    onToggled: { sv.showAll = checked; sv.loadSnapshots() }
                }
                PushButton {
                    text: sv.loading ? "Loading…" : "Refresh"
                    enabled: !sv.loading
                    onClicked: sv.loadSnapshots()
                }
                PushButton {
                    text: "Prune Old…"
                    enabled: !sv.win.runState.active
                    onClicked: sv.win.openPruneSheet()
                }
                PushButton {
                    text: "Verify Backup"
                    primary: true
                    enabled: !sv.win.runState.active
                    onClicked: sv.win.startVerify(false)
                }
            }

            // Active Services row (Mount + Cairn)
            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                // Mount card
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 74
                    radius: Theme.glassRadius
                    color: Theme.field
                    border.color: sv.win.runState.mount_active ? Qt.rgba(Theme.good.r, Theme.good.g, Theme.good.b, 0.5) : Theme.separator
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10
                        Rectangle { width: 9; height: 9; radius: 4.5; color: sv.win.runState.mount_active ? Theme.good : Theme.fgTertiary }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 2
                            GLabel { Layout.fillWidth: true; text: "FUSE Snapshot Mount"; font.weight: Font.DemiBold }
                            GLabel {
                                Layout.fillWidth: true
                                font.pixelSize: Theme.small; color: Theme.fgSecondary
                                text: sv.win.runState.mount_active
                                      ? ("Mounted: " + sv.win.runState.mount_snapshot)
                                      : "Mount snapshot in Files"
                            }
                        }
                        PushButton {
                            text: sv.win.runState.mount_active ? "Unmount" : "Mount"
                            destructive: sv.win.runState.mount_active === true
                            onClicked: sv.win.runState.mount_active ? sv.win.unmountSnapshot() : sv.win.mountSnapshot(sv.selectedSnapId)
                        }
                    }
                }

                // Cairn Backup Manager card
                Rectangle {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    implicitHeight: 74
                    radius: Theme.glassRadius
                    color: Theme.field
                    border.color: sv.win.usingCairn ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.45) : Theme.separator
                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 14
                        spacing: 10
                        Rectangle { width: 9; height: 9; radius: 4.5; color: sv.win.usingCairn ? Theme.good : Theme.fgTertiary }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 2
                            GLabel { Layout.fillWidth: true; text: "Cairn Backup Manager"; font.weight: Font.DemiBold }
                            GLabel {
                                Layout.fillWidth: true
                                font.pixelSize: Theme.small; color: Theme.fgSecondary
                                text: sv.win.usingCairn
                                      ? ((sv.win.cairnInfo.effective_repo_name || sv.win.cairnInfo.effective_repo_id)
                                         + (sv.win.cairnInfo.effective_plan_name
                                            ? (" · " + sv.win.cairnInfo.effective_plan_name)
                                            : " · Browse & restore"))
                                      : "Browse snapshots & restore"
                            }
                        }
                        PushButton {
                            visible: sv.win.usingCairn && !sv.win.cairnInfo.effective_plan_id
                            text: "Link Plan"
                            tip: "Create a manual \"Google Takeout\" backup plan in Cairn"
                            onClicked: sv.win.setupCairnPlan("")
                        }
                        PushButton {
                            text: "Open Cairn"
                            primary: true
                            enabled: sv.win.cairnInfo.available === true
                            onClicked: sv.win.openCairn("repo", sv.win.cairnInfo.effective_repo_id || "")
                        }
                    }
                }
            }

            // Snapshots list
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: Math.max(120, snapCol.implicitHeight + 12)
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator

                Column {
                    id: snapCol
                    anchors.left: parent.left; anchors.right: parent.right
                    y: 6

                    Item {
                        visible: sv.loading
                        width: parent.width; height: 96
                        Row {
                            anchors.centerIn: parent; spacing: 8
                            BusyDots { running: true; anchors.verticalCenter: parent.verticalCenter }
                            GLabel { text: "Fetching snapshots from restic…"; color: Theme.fgSecondary; anchors.verticalCenter: parent.verticalCenter }
                        }
                    }

                    Item {
                        visible: !sv.loading && sv.win.snapshots.length === 0
                        width: parent.width; height: 96
                        Column {
                            anchors.centerIn: parent; spacing: 8
                            GLabel {
                                anchors.horizontalCenter: parent.horizontalCenter
                                color: Theme.fgSecondary
                                text: "No snapshots loaded yet."
                            }
                            PushButton {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "Load Snapshots"
                                onClicked: sv.loadSnapshots()
                            }
                        }
                    }

                    Repeater {
                        model: sv.loading ? [] : sv.win.snapshots.slice().reverse()
                        Item {
                            id: srow
                            required property var modelData
                            required property int index
                            readonly property string sid: modelData.short_id || (modelData.id || "").slice(0, 8)
                            readonly property bool selected: sv.selectedSnapId === sid
                            width: parent.width; height: 54

                            Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                            Rectangle {
                                anchors.fill: parent; anchors.margins: 4; radius: Theme.radius
                                color: srow.selected ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16)
                                     : sma.containsMouse ? Theme.hover : "transparent"
                            }
                            MouseArea {
                                id: sma
                                anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                onClicked: sv.selectedSnapId = srow.sid
                            }

                            RowLayout {
                                anchors.fill: parent; anchors.leftMargin: 16; anchors.rightMargin: 14; spacing: 12
                                GLabel {
                                    width: 78
                                    font.family: Theme.mono
                                    font.weight: Font.DemiBold
                                    color: Theme.accent
                                    text: srow.sid
                                }
                                ColumnLayout {
                                    Layout.fillWidth: true; spacing: 2
                                    RowLayout {
                                        spacing: 8
                                        GLabel {
                                            font.weight: Font.DemiBold
                                            text: Theme.fmtDateTime(modelData.time)
                                        }
                                        GLabel {
                                            font.pixelSize: Theme.small
                                            color: Theme.fgSecondary
                                            text: "(" + Theme.fmtRelTime(modelData.time) + ")  ·  " + (modelData.hostname || "")
                                        }
                                    }
                                    GLabel {
                                        Layout.fillWidth: true
                                        font.pixelSize: Theme.caption
                                        color: Theme.fgTertiary
                                        text: ((modelData.paths || []).join(", ")) + (modelData.tags && modelData.tags.length ? ("  [" + modelData.tags.join(", ") + "]") : "")
                                    }
                                }
                                PushButton {
                                    text: "Mount"
                                    enabled: !sv.win.runState.mount_active
                                    onClicked: sv.win.mountSnapshot(srow.sid)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
