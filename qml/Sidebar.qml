import QtQuick
import QtQuick.Controls.Basic

// Finder / Hearth-style sidebar for Autotakeout.
Rectangle {
    id: sb
    property var win
    color: Theme.sidebar

    component NavRow: Item {
        id: r
        property string label: ""
        property string icon: ""
        property bool selected: false
        property int count: 0
        property bool alert: false
        property color dotColor: "transparent"
        property string tip: ""
        signal clicked()
        width: parent ? parent.width : 220
        height: Theme.sidebarRow

        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8
            radius: Theme.radius
            color: r.selected ? Theme.accent : ma.containsMouse ? Theme.hover : "transparent"
        }
        Row {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.right: badgeRow.left
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8
            GIcon {
                name: r.icon
                size: 16
                anchors.verticalCenter: parent.verticalCenter
                tint: r.selected ? Theme.accentText : Theme.fgSecondary
            }
            GLabel {
                text: r.label
                color: r.selected ? Theme.accentText : Theme.fg
                width: Math.max(20, parent.width - 24)
            }
        }
        Row {
            id: badgeRow
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6
            Rectangle {
                visible: r.dotColor.a > 0
                width: 7; height: 7; radius: 3.5
                anchors.verticalCenter: parent.verticalCenter
                color: r.selected ? Theme.accentText : r.dotColor
            }
            Rectangle {
                visible: r.count > 0
                height: 17; width: Math.max(17, n.implicitWidth + 10); radius: 8.5
                anchors.verticalCenter: parent.verticalCenter
                color: r.selected ? Qt.rgba(1, 1, 1, 0.25) : r.alert ? Theme.danger : Theme.field
                GLabel {
                    id: n
                    anchors.centerIn: parent
                    text: String(r.count)
                    font.pixelSize: Theme.caption
                    font.bold: true
                    color: r.alert || r.selected ? "white" : Theme.fgSecondary
                }
            }
        }
        MouseArea { id: ma; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: r.clicked() }
        GTip { visible: ma.containsMouse && r.tip !== ""; text: r.tip }
    }

    component SectionHeader: Item {
        property string label: ""
        width: parent ? parent.width : 220
        height: Math.round(30 * Theme.pt)
        GLabel {
            anchors.left: parent.left
            anchors.leftMargin: 16
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 4
            text: parent.label
            font.pixelSize: Theme.small
            font.weight: Font.DemiBold
            color: Theme.fgSecondary
        }
    }

    Flickable {
        id: sideFlick
        anchors.fill: parent
        anchors.topMargin: 6
        contentHeight: col.implicitHeight + 20
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: sideFlick; notch: Theme.sidebarRow * 2 }

        Column {
            id: col
            width: parent.width

            SectionHeader { label: "Autotakeout" }
            NavRow {
                label: "Overview"
                icon: "view-dashboard|go-home|computer"
                selected: sb.win.page === "overview"
                dotColor: sb.win.runState.active ? Theme.accent
                        : sb.win.reminder.due ? Theme.warn
                        : sb.win.runState.exit_status === "error" ? Theme.danger
                        : "transparent"
                tip: "Takeout pipeline status, readiness, and quick actions (Ctrl+1)"
                onClicked: sb.win.go("overview")
            }
            NavRow {
                label: "Live Output"
                icon: Theme.glyph("document-open-recent|view-history|appointment-soon")
                selected: sb.win.page === "log"
                dotColor: sb.win.runState.active ? Theme.good : "transparent"
                tip: "Live log stream from autotakeout.py (Ctrl+2)"
                onClicked: sb.win.go("log")
            }
            NavRow {
                label: "Snapshots"
                icon: "drive-harddisk|folder-cloud|view-history"
                selected: sb.win.page === "snapshots"
                count: sb.win.snapshots.length
                tip: "Browse, mount, verify, and prune restic snapshots (Ctrl+3)"
                onClicked: sb.win.go("snapshots")
            }
            NavRow {
                label: "Monthly Reminder"
                icon: "clock|appointment-soon|preferences-system-time"
                selected: sb.win.page === "reminder"
                dotColor: sb.win.reminder.due ? Theme.warn : sb.win.reminder.enabled ? Theme.good : Theme.fgTertiary
                tip: "Configure monthly backup reminders via systemd --user timer (Ctrl+4)"
                onClicked: sb.win.go("reminder")
            }
            NavRow {
                label: "Configuration"
                icon: "configure|preferences-system"
                selected: sb.win.page === "config"
                dotColor: (!sb.win.envInfo.credentials_ok || !sb.win.envInfo.browser_ok) ? Theme.warn : "transparent"
                tip: "Takeout products, Gmail OAuth, paths, and Backblaze B2 / restic (Ctrl+5)"
                onClicked: sb.win.go("config")
            }

            Item { width: 1; height: 10 }
            SectionHeader { label: "Services" }
            NavRow {
                visible: sb.win.cairnInfo.available === true
                label: "Open in Cairn"
                icon: Theme.glyph("drive-harddisk|folder-cloud")
                dotColor: sb.win.usingCairn ? Theme.good : "transparent"
                tip: sb.win.cairnInfo.effective_repo_name
                     ? ("Open " + sb.win.cairnInfo.effective_repo_name + " in Cairn backup manager")
                     : "Open Cairn backup manager"
                onClicked: sb.win.openCairn("", "")
            }
            NavRow {
                label: sb.win.runState.mount_active ? "Unmount Snapshot" : "Mount Latest Snapshot"
                icon: "drive-removable-media|folder-remote|folder"
                dotColor: sb.win.runState.mount_active ? Theme.good : "transparent"
                tip: sb.win.runState.mount_active
                     ? "Stop FUSE mount for " + sb.win.runState.mount_snapshot
                     : "FUSE-mount the latest restic snapshot and open it in Files"
                onClicked: sb.win.runState.mount_active ? sb.win.unmountSnapshot() : sb.win.mountSnapshot("")
            }
            NavRow {
                visible: sb.win.latchAvailable
                label: "Open Latch"
                icon: Theme.glyph("system-lock-screen|security-high|changes-prevent")
                tip: "Open Latch password manager for your Google password"
                onClicked: sb.win.openLatch("")
            }

            Item { width: 1; height: 10 }
            SectionHeader { label: "Folders" }
            NavRow {
                label: "Merged Output"
                icon: "folder-open|folder"
                tip: sb.win.envInfo.merged_dir || "Open merged Takeout directory"
                onClicked: if (sb.win.envInfo.merged_dir) sb.win.at.openPath(sb.win.envInfo.merged_dir)
            }
            NavRow {
                label: "Raw Archives"
                icon: "package-x-generic|folder-download|folder"
                count: sb.win.envInfo.raw_archives || 0
                tip: sb.win.envInfo.raw_dir || "Open raw .tgz archive directory"
                onClicked: if (sb.win.envInfo.raw_dir) sb.win.at.openPath(sb.win.envInfo.raw_dir)
            }
        }
    }
}
