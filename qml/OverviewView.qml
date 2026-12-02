import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Main dashboard: monthly reminder banner, live pipeline & email-wait card,
// summary metrics, quick actions, readiness checklist, and recent runs.
Item {
    id: ov
    property var win
    property int nowSecs: Math.floor(Date.now() / 1000)

    Timer {
        interval: 1000
        running: ov.visible && ov.win.runState.waiting_email === true
        repeat: true
        onTriggered: ov.nowSecs = Math.floor(Date.now() / 1000)
    }

    function phaseIndex(p) {
        if (p === "b2") return 0
        if (p === "gmail") return 1
        if (p === "browser" || p === "creating_export") return 2
        if (p === "checking_email" || p === "waiting_email" || p === "resolving") return 3
        if (p === "downloading") return 4
        if (p === "extracting") return 5
        if (p === "backup" || p === "verifying" || p === "complete") return 6
        return 0
    }

    function fmtLastBackup() {
        if (!ov.win.envInfo.effective_last_completed_at) return "Never"
        const d = ov.win.reminder.days_since_last
        if (d === 0) return "Today"
        if (d === 1) return "1d ago"
        if (d !== null && d !== undefined) return d + "d ago"
        return Theme.fmtRelTime(ov.win.envInfo.effective_last_completed_at * 1000)
    }

    function fmtCountdown(targetUnix) {
        if (!targetUnix || targetUnix <= 0) return ""
        const rem = Math.max(0, targetUnix - ov.nowSecs)
        const m = Math.floor(rem / 60)
        const s = rem % 60
        return m + "m " + (s < 10 ? "0" : "") + s + "s"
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
            spacing: 18

            // Header
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    GLabel {
                        text: "Overview"
                        font.pixelSize: Theme.large
                        font.weight: Font.DemiBold
                    }
                    GLabel {
                        color: Theme.fgSecondary
                        font.pixelSize: Theme.small
                        text: {
                            const prods = (ov.win.cfg.products || []).join(", ") || "Google Photos, Mail, Drive"
                            const target = ov.win.usingCairn
                                ? ("Cairn · " + (ov.win.cairnInfo.effective_repo_name || ov.win.cairnInfo.effective_repo_id))
                                : (ov.win.cfg.restic_repo || ov.win.cfg.b2_bucket || "No restic repo configured")
                            return prods + "  ·  " + target
                        }
                    }
                }
                PushButton {
                    visible: !ov.win.runState.active
                    text: "Custom Run…"
                    tip: "Start a Takeout run with custom flags (new export, force login, skip restic…)"
                    onClicked: ov.win.openRunOptions()
                }
                PushButton {
                    visible: !ov.win.runState.active
                    text: ov.win.startLabel
                    primary: true
                    tip: ov.win.runState.resumable ? "Continue the stopped Takeout run where it left off: archives already downloaded are kept" : "Check Gmail, create/wait for Takeout export, download, merge, and back up to restic"
                    onClicked: ov.win.startTakeout({})
                }
                PushButton {
                    visible: ov.win.runState.active === true
                    text: "Hide to Tray"
                    tip: "Keep Autotakeout running in the system tray while waiting for your email"
                    onClicked: ov.win.hideToTray()
                }
                PushButton {
                    visible: ov.win.runState.active === true
                    text: "Stop Run"
                    destructive: true
                    tip: "Gracefully stop the running Autotakeout operation"
                    onClicked: ov.win.stopRun()
                }
            }

            // Monthly reminder due banner
            Rectangle {
                visible: ov.win.reminder.due === true && !ov.win.runState.active
                Layout.fillWidth: true
                implicitHeight: remRow.implicitHeight + 24
                radius: Theme.glassRadius
                color: Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, Theme.dark ? 0.14 : 0.12)
                border.color: Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, 0.45)

                RowLayout {
                    id: remRow
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12
                    GIcon { name: "appointment-soon|clock"; size: 22; tint: Theme.warn }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        GLabel {
                            text: "Monthly Google Takeout Reminder"
                            font.weight: Font.DemiBold
                        }
                        GLabel {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            elide: Text.ElideNone
                            font.pixelSize: Theme.small
                            color: Theme.fgSecondary
                            text: ov.win.reminder.days_since_last !== null && ov.win.reminder.days_since_last !== undefined
                                  ? ("Your last completed Takeout backup was " + ov.win.reminder.days_since_last + " days ago. Ready to start a fresh export?")
                                  : "No completed Takeout backup has been recorded yet. Start a run to export and back up your Google data."
                        }
                    }
                    PushButton {
                        text: "Snooze 3d"
                        tip: "Remind me again in 3 days"
                        onClicked: ov.win.snoozeReminder(3)
                    }
                    PushButton {
                        text: "Run Now"
                        primary: true
                        onClicked: ov.win.startTakeout({})
                    }
                }
            }

            // Active live pipeline / waiting-for-email card
            Rectangle {
                visible: ov.win.runState.active === true
                Layout.fillWidth: true
                implicitHeight: liveCol.implicitHeight + 28
                radius: Theme.glassRadius
                color: Theme.field
                border.color: ov.win.hasPrompt || !!ov.win.runState.attention_message
                              ? Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, 0.65)
                              : Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.5)

                ColumnLayout {
                    id: liveCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        BusyDots { running: true }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1
                            GLabel {
                                font.weight: Font.DemiBold
                                text: ov.win.runState.label || "Running Autotakeout"
                            }
                            GLabel {
                                Layout.fillWidth: true
                                font.pixelSize: Theme.small
                                color: ov.win.hasPrompt ? Theme.warn : Theme.fgSecondary
                                text: {
                                    if (ov.win.hasPrompt) return "Waiting for your input: " + (ov.win.promptObj.title || "Action needed")
                                    if (ov.win.runState.waiting_email && ov.win.runState.next_check_unix > 0) {
                                        return "Waiting for Takeout email from Google  ·  Next Gmail check in " + ov.fmtCountdown(ov.win.runState.next_check_unix)
                                    }
                                    return ov.win.runState.phase_detail || "Working…"
                                }
                            }
                        }
                        PushButton {
                            visible: ov.win.runState.waiting_email === true
                            text: "Check Gmail Now"
                            primary: true
                            tip: "Poll Gmail immediately instead of waiting for the next interval"
                            onClicked: ov.win.checkGmailNow()
                        }
                        PushButton {
                            text: "Live Log"
                            onClicked: ov.win.go("log")
                        }
                    }

                    // What the user has to do right now (sign in, verify...):
                    // the run waits on it, so it is the loudest thing here.
                    Rectangle {
                        visible: !!ov.win.runState.attention_message
                        Layout.fillWidth: true
                        implicitHeight: attnCol.implicitHeight + 20
                        radius: Theme.radius
                        color: Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, 0.14)
                        border.color: Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, 0.7)
                        ColumnLayout {
                            id: attnCol
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 4
                            GLabel {
                                text: "Action needed"
                                font.weight: Font.DemiBold
                                color: Theme.warn
                            }
                            GLabel {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                text: ov.win.runState.attention_message || ""
                            }
                        }
                    }

                    // 7-stage horizontal stepper for Takeout runs
                    RowLayout {
                        visible: ov.win.runState.kind === "takeout"
                        Layout.fillWidth: true
                        spacing: 6
                        Repeater {
                            model: ["B2 & Restic", "Gmail", "Browser", "Wait Email", "Download", "Extract", "Backup"]
                            Rectangle {
                                required property var modelData
                                required property int index
                                readonly property int curIdx: ov.phaseIndex(ov.win.runState.phase)
                                readonly property bool done: index < curIdx
                                readonly property bool current: index === curIdx
                                Layout.fillWidth: true
                                height: 26
                                radius: 13
                                color: current ? Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.22)
                                     : done ? Qt.rgba(Theme.good.r, Theme.good.g, Theme.good.b, 0.14)
                                     : Theme.hover
                                border.width: current ? 1 : 0
                                border.color: Theme.accent
                                Row {
                                    anchors.centerIn: parent
                                    spacing: 5
                                    Rectangle {
                                        width: 6; height: 6; radius: 3
                                        anchors.verticalCenter: parent.verticalCenter
                                        color: done ? Theme.good : current ? Theme.accent : Theme.fgTertiary
                                    }
                                    GLabel {
                                        text: modelData
                                        font.pixelSize: Theme.caption
                                        font.weight: current ? Font.DemiBold : Font.Normal
                                        color: current ? Theme.fg : done ? Theme.good : Theme.fgSecondary
                                    }
                                }
                            }
                        }
                    }

                    // Download progress: archives N/total, then the current file
                    ColumnLayout {
                        readonly property var rs: ov.win.runState
                        visible: rs.phase === "downloading" && !!rs.download_filename
                        Layout.fillWidth: true
                        spacing: 8
                        ProgressLine {
                            Layout.fillWidth: true
                            visible: (parent.rs.download_total || 0) > 0
                            label: "Downloading archive " + (parent.rs.download_index || 0) + " of " + (parent.rs.download_total || 0)
                            status: Math.max(0, (parent.rs.download_index || 1) - 1) + " of " + (parent.rs.download_total || 0) + " done · " + Math.round(100 * fraction) + "%"
                            fraction: {
                                const tot = parent.rs.download_total || 0
                                if (tot <= 0) return 0
                                const bytes = parent.rs.download_total_bytes || 0
                                const cur = bytes > 0 ? Math.min(1, (parent.rs.download_received || 0) / bytes) : 0
                                return Math.min(1, ((parent.rs.download_index || 1) - 1 + cur) / tot)
                            }
                        }
                        ProgressLine {
                            Layout.fillWidth: true
                            mono: true
                            label: parent.rs.download_filename || ""
                            status: {
                                const rx = parent.rs.download_received || 0
                                const tot = parent.rs.download_total_bytes || 0
                                if (tot > 0)
                                    return Theme.fmtBytes(rx) + " / " + Theme.fmtBytes(tot) + " (" + Math.round((rx / tot) * 100) + "%)"
                                return Theme.fmtBytes(rx)
                            }
                            fraction: {
                                const tot = parent.rs.download_total_bytes || 0
                                return tot > 0 ? (parent.rs.download_received || 0) / tot : -1
                            }
                        }
                    }

                    // Extraction progress: runs alongside downloads, then as its own step
                    ColumnLayout {
                        readonly property var rs: ov.win.runState
                        visible: rs.active && (rs.extract_total || 0) > 0
                                 && (rs.phase === "downloading" || rs.phase === "extracting")
                        Layout.fillWidth: true
                        spacing: 8
                        ProgressLine {
                            Layout.fillWidth: true
                            label: {
                                const done = parent.rs.extract_done || 0
                                const tot = parent.rs.extract_total || 0
                                if (done >= tot) return "Extracted all " + tot + " archives"
                                if ((parent.rs.extract_index || 0) > done)
                                    return "Extracting archive " + parent.rs.extract_index + " of " + tot
                                return "Extracted " + done + " of " + tot + " archives, waiting for downloads"
                            }
                            status: (parent.rs.extract_done || 0) + " of " + (parent.rs.extract_total || 0) + " done · " + Math.round(100 * fraction) + "%"
                            fraction: {
                                const tot = parent.rs.extract_total || 0
                                if (tot <= 0) return 0
                                const done = parent.rs.extract_done || 0
                                const cur = done < tot && (parent.rs.extract_index || 0) > done
                                          ? (parent.rs.extract_percent || 0) / 100 : 0
                                return Math.min(1, (done + cur) / tot)
                            }
                        }
                        ProgressLine {
                            Layout.fillWidth: true
                            visible: (parent.rs.extract_done || 0) < (parent.rs.extract_total || 0)
                                     && (parent.rs.extract_index || 0) > (parent.rs.extract_done || 0)
                            mono: true
                            label: parent.rs.extract_filename || ""
                            status: Math.round(parent.rs.extract_percent || 0) + "%"
                            fraction: (parent.rs.extract_percent || 0) / 100
                        }
                    }

                    // Helpful tray note while waiting for email
                    GLabel {
                        visible: ov.win.runState.waiting_email === true
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                        font.pixelSize: Theme.small
                        color: Theme.fgSecondary
                        text: "Google Takeout archives can take minutes to hours. You can close this window to the Hearth system tray — Autotakeout will keep polling Gmail and notify you the moment your export is ready."
                    }
                }
            }

            // Summary metric cards (4-up, exact Cairn Hearth layout)
            RowLayout {
                Layout.fillWidth: true
                spacing: 12
                Repeater {
                    model: [
                        {
                            label: "Last Backup",
                            value: ov.fmtLastBackup(),
                            sub: ov.win.envInfo.effective_last_completed_at
                                 ? Theme.fmtDateTime(ov.win.envInfo.effective_last_completed_at * 1000)
                                 : "Run Takeout to begin",
                            tone: ov.win.reminder.due ? "warn" : ov.win.envInfo.effective_last_completed_at ? "good" : "neutral"
                        },
                        {
                            label: "Takeout Products",
                            value: String((ov.win.cfg.products || []).length),
                            sub: (ov.win.cfg.products || []).join(", ") || "None selected",
                            tone: "neutral"
                        },
                        {
                            label: "Merged Archive",
                            value: ov.win.envInfo.merged_bytes > 0
                                   ? Theme.fmtBytes(ov.win.envInfo.merged_bytes)
                                   : (ov.win.envInfo.raw_archives > 0 ? Theme.fmtBytes(ov.win.envInfo.raw_bytes) : "—"),
                            sub: ov.win.envInfo.merged_files > 0
                                 ? (ov.win.envInfo.merged_files.toLocaleString() + " files verified")
                                 : (ov.win.envInfo.raw_archives > 0 ? (ov.win.envInfo.raw_archives + " raw archive(s)") : "No manifest yet"),
                            tone: "neutral"
                        },
                        {
                            label: "Monthly Reminder",
                            value: !ov.win.reminder.enabled ? "Paused"
                                   : ov.win.reminder.due ? "Due Now"
                                   : ov.win.reminder.snoozed ? "Snoozed"
                                   : ("In " + ov.win.reminder.days_until_due + "d"),
                            sub: ov.win.reminder.timer_active
                                 ? ("Timer active · " + (ov.win.reminder.next_due_date || "monthly"))
                                 : (ov.win.reminder.enabled ? "Click Reminder to sync timer" : "Disabled"),
                            tone: ov.win.reminder.due ? "warn" : ov.win.reminder.enabled ? "good" : "neutral"
                        }
                    ]
                    Rectangle {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 74
                        radius: Theme.glassRadius
                        color: Theme.field
                        border.color: Theme.separator
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 2
                            GLabel { Layout.fillWidth: true; text: modelData.label; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            GLabel {
                                Layout.fillWidth: true
                                text: modelData.value
                                font.pixelSize: Theme.title + 2
                                font.weight: Font.DemiBold
                                color: modelData.tone === "good" ? Theme.good
                                     : modelData.tone === "warn" ? Theme.warn
                                     : Theme.fg
                            }
                            GLabel { Layout.fillWidth: true; text: modelData.sub; font.pixelSize: Theme.caption; color: Theme.fgTertiary }
                        }
                    }
                }
            }

            // Quick Actions
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                GLabel { text: "Quick Actions"; font.pixelSize: Theme.title; font.weight: Font.DemiBold }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: qaFlow.implicitHeight + 24
                    radius: Theme.glassRadius
                    color: Theme.field
                    border.color: Theme.separator
                    Flow {
                        id: qaFlow
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 8
                        PushButton {
                            text: ov.win.usingCairn ? "Back Up via Cairn" : "Backup Merged to Restic"
                            enabled: !ov.win.runState.active
                            tip: ov.win.usingCairn
                                 ? "Run the linked Google Takeout backup plan in Cairn"
                                 : "Back up and verify already-extracted files without touching Gmail or Takeout"
                            onClicked: ov.win.startBackup()
                        }
                        PushButton {
                            text: "Verify Backup"
                            enabled: !ov.win.runState.active
                            tip: ov.win.usingCairn
                                 ? "Run integrity check on the linked Cairn repository"
                                 : "Verify restic manifest, sample hashes, and 1% data check"
                            onClicked: ov.win.startVerify(false)
                        }
                        PushButton {
                            text: "Extract Raw Archives"
                            enabled: !ov.win.runState.active
                            tip: "Extract downloaded .tgz files from raw into merged"
                            onClicked: ov.win.startExtract()
                        }
                        PushButton {
                            text: "Log In to Google"
                            enabled: !ov.win.runState.active
                            tip: "Refresh Gmail OAuth and browser Google login profile"
                            onClicked: ov.win.startLogin()
                        }
                        PushButton {
                            visible: ov.win.cairnInfo.available === true
                            text: "Open in Cairn"
                            tip: "Open the linked Takeout repository & snapshots in Cairn"
                            onClicked: ov.win.openCairn("", "")
                        }
                        PushButton {
                            text: ov.win.runState.mount_active ? "Unmount Snapshot" : "Mount Latest Snapshot"
                            tip: "FUSE-mount the latest restic snapshot in your file manager"
                            onClicked: ov.win.runState.mount_active ? ov.win.unmountSnapshot() : ov.win.mountSnapshot("")
                        }
                    }
                }
            }

            // Environment & Setup Readiness
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    GLabel { Layout.fillWidth: true; text: "Setup Readiness"; font.pixelSize: Theme.title; font.weight: Font.DemiBold }
                    GButton { text: "Configure…"; onClicked: ov.win.go("config") }
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: readyCol.implicitHeight + 8
                    radius: Theme.glassRadius
                    color: Theme.field
                    border.color: Theme.separator
                    Column {
                        id: readyCol
                        anchors.left: parent.left; anchors.right: parent.right
                        y: 4
                        Repeater {
                            model: [
                                {
                                    ok: ov.win.envInfo.credentials_ok && ov.win.envInfo.gmail_token_ok,
                                    warn: ov.win.envInfo.credentials_ok && !ov.win.envInfo.gmail_token_ok,
                                    title: "Gmail API OAuth",
                                    detail: ov.win.envInfo.credentials_ok
                                            ? (ov.win.envInfo.gmail_token_ok ? "Credentials & Gmail token ready" : "Client JSON found — OAuth sign-in will run on next start")
                                            : "Missing client_secret_*.json — select in Configuration"
                                },
                                {
                                    ok: ov.win.envInfo.browser_ok && ov.win.envInfo.browser_profile_ok,
                                    warn: ov.win.envInfo.browser_ok && !ov.win.envInfo.browser_profile_ok,
                                    title: "Browser Profile",
                                    detail: ov.win.envInfo.browser_ok
                                            ? ((ov.win.envInfo.effective_browser || ov.win.cfg.browser) + (ov.win.envInfo.browser_profile_ok ? " (logged in)" : " (login required)"))
                                            : "Configure Brave/Chrome/Chromium executable"
                                },
                                {
                                    ok: ov.win.usingCairn
                                        ? true
                                        : (ov.win.envInfo.restic_configured && ov.win.envInfo.b2_secrets_ok && ov.win.envInfo.restic_password_ok),
                                    warn: !ov.win.usingCairn && ov.win.envInfo.restic_configured && (!ov.win.envInfo.b2_secrets_ok || !ov.win.envInfo.restic_password_ok),
                                    title: ov.win.usingCairn ? "Cairn Backup Manager" : "Backblaze B2 & Restic",
                                    detail: ov.win.usingCairn
                                            ? ("Repo: " + (ov.win.cairnInfo.effective_repo_name || ov.win.cairnInfo.effective_repo_id)
                                               + (ov.win.cairnInfo.effective_plan_name
                                                  ? ("  ·  Plan: " + ov.win.cairnInfo.effective_plan_name)
                                                  : "  ·  Plan auto-created on first backup"))
                                            : ov.win.envInfo.restic_configured
                                              ? ((ov.win.cfg.restic_repo || ("b2:" + ov.win.cfg.b2_bucket)) + (ov.win.envInfo.b2_secrets_ok ? " · B2 keys stored" : " · B2 keys needed"))
                                              : "Optional — link a Cairn repo or B2 bucket"
                                },
                                {
                                    ok: ov.win.latchAvailable === true,
                                    warn: false,
                                    title: "Latch Password Manager",
                                    detail: ov.win.latchAvailable
                                            ? "Detected — Google re-auth prompt can open Latch directly"
                                            : "Not detected on PATH (manual password entry available)"
                                }
                            ]
                            Item {
                                required property var modelData
                                required property int index
                                width: parent.width; height: 42
                                Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                                Rectangle { anchors.fill: parent; anchors.margins: 3; radius: Theme.radius; color: rma.containsMouse ? Theme.hover : "transparent" }
                                MouseArea {
                                    id: rma
                                    anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: ov.win.go("config")
                                }
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 10
                                    Rectangle {
                                        width: 8; height: 8; radius: 4
                                        color: modelData.ok ? Theme.good : modelData.warn ? Theme.warn : Theme.fgTertiary
                                    }
                                    GLabel {
                                        width: 170
                                        font.weight: Font.DemiBold
                                        font.pixelSize: Theme.small
                                        text: modelData.title
                                    }
                                    GLabel {
                                        Layout.fillWidth: true
                                        font.pixelSize: Theme.small
                                        color: Theme.fgSecondary
                                        text: modelData.detail
                                    }
                                }
                            }
                        }
                    }
                }
            }

            // Recent Runs
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    GLabel { Layout.fillWidth: true; text: "Recent Runs"; font.pixelSize: Theme.title; font.weight: Font.DemiBold }
                    GButton { text: "Live Output"; onClicked: ov.win.go("log") }
                }
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: histCol.implicitHeight + 8
                    radius: Theme.glassRadius
                    color: Theme.field
                    border.color: Theme.separator
                    Column {
                        id: histCol
                        anchors.left: parent.left; anchors.right: parent.right
                        y: 4
                        GLabel {
                            visible: ((ov.win.history.entries) || []).length === 0
                            width: parent.width; height: 46
                            horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter
                            color: Theme.fgSecondary
                            text: "No GUI runs recorded yet."
                        }
                        Repeater {
                            model: ((ov.win.history.entries) || []).slice(0, 6)
                            Item {
                                required property var modelData
                                required property int index
                                width: parent.width; height: 40
                                Rectangle { visible: index > 0; x: 12; width: parent.width - 24; height: 1; color: Theme.separator }
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 14; anchors.rightMargin: 14; spacing: 10
                                    Rectangle { width: 8; height: 8; radius: 4; color: Theme.statusColor(modelData.status) }
                                    GLabel {
                                        width: 82
                                        font.weight: Font.DemiBold
                                        font.pixelSize: Theme.small
                                        text: (modelData.kind || "run").charAt(0).toUpperCase() + (modelData.kind || "run").slice(1)
                                    }
                                    GLabel {
                                        Layout.fillWidth: true
                                        font.pixelSize: Theme.small
                                        color: modelData.status === "error" ? Theme.danger : Theme.fg
                                        text: modelData.summary || ""
                                    }
                                    GLabel {
                                        font.pixelSize: Theme.small
                                        color: Theme.fgSecondary
                                        text: Theme.fmtRelTime((modelData.ended_at || modelData.started_at || 0) * 1000)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
