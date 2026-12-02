import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Window
import QtCore as QC
import GlobalMenu
import Autotakeout

// Autotakeout main window: Hearth / macOS 26 frameless liquid-glass chrome,
// GlobalMenuBar + in-window AppMenu, system tray email-wait mode, Latch
// password prompt integration, and monthly systemd reminder management.
ApplicationWindow {
    id: win

    // The window's size, and whether it was maximized, come back at the next
    // start (where it goes is arbor's: Wayland apps can't place themselves).
    QC.Settings {
        id: windowPlace
        category: "window"
        location: QC.StandardPaths.writableLocation(QC.StandardPaths.AppConfigLocation) + "/window.ini"
        property int width: 0
        property int height: 0
        property bool maximized: false
        property bool restored: false
        property bool maximizeWhenShown: false
        function note() {
            if (!restored) return
            if (win.visibility === Window.Maximized || win.visibility === Window.FullScreen) maximized = true
            else if (win.visibility === Window.Windowed) { maximized = false; width = win.width; height = win.height }
        }
        Component.onCompleted: {
            if (width >= win.minimumWidth && height >= win.minimumHeight) { win.width = width; win.height = height }
            if (maximized) { if (win.visible) win.showMaximized(); else maximizeWhenShown = true }
            restored = true
        }
    }
    Connections {
        target: win
        function onWidthChanged() { windowPlace.note() }
        function onHeightChanged() { windowPlace.note() }
        function onVisibilityChanged() { windowPlace.note() }
        function onVisibleChanged() {
            if (win.visible && windowPlace.maximizeWhenShown) { windowPlace.maximizeWhenShown = false; win.showMaximized() }
        }
    }
    flags: Qt.Window | Qt.FramelessWindowHint
    visible: wanted
    property bool wanted: at.env("AUTOTAKEOUT_BACKGROUND") === ""

    width: 1120
    height: 740
    minimumWidth: 780
    minimumHeight: 520
    title: "Autotakeout"
    color: Theme.window

    onVisibleChanged: at.setWindowVisible(visible)

    onClosing: close => {
        const keepInTray = (appSettings.close_to_tray !== false || runState.active === true)
            && at.env("AUTOTAKEOUT_SCREENSHOT") === ""
            && at.env("AUTOTAKEOUT_TEST") === ""
        if (keepInTray) {
            close.accepted = false
            wanted = false
            return
        }
        at.quitApp()
    }

    onVisibilityChanged: v => {
        if (v === Window.Minimized && appSettings.minimize_to_tray === true && at.env("AUTOTAKEOUT_SCREENSHOT") === "") {
            wanted = false
        }
    }

    function bringToFront() {
        wanted = true
        if (win.visibility === Window.Minimized) win.showNormal()
        win.raise()
        win.requestActivate()
    }

    function hideToTray() {
        wanted = false
    }

    Autotakeout {
        id: backend
        onActivateRequested: json => {
            let r = {}
            try { r = JSON.parse(json) || {} } catch (e) {}
            if (r.background) return
            if (r.confirm_stop) {
                win.bringToFront()
                win.stopRun()
                return
            }
            if (r.toggle) {
                if (win.visible && win.active) win.hideToTray()
                else win.bringToFront()
            } else {
                win.bringToFront()
            }
        }
        onToastEvent: (msg, isError) => {
            toast.show(msg, [], isError)
        }
        onQuitRequested: {
            win.wanted = false
            backend.quitApp()
        }
    }

    readonly property var at: backend
    readonly property alias toast: toast

    // ---- Reactive JSON state from Rust ----
    readonly property var status: { try { return JSON.parse(at.statusJson || "{}") } catch (e) { return {} } }
    readonly property var runState: { try { return JSON.parse(at.runJson || "{}") } catch (e) { return {} } }
    readonly property var promptObj: { try { return JSON.parse(at.promptJson || "{}") } catch (e) { return {} } }
    readonly property var snapshots: { try { return JSON.parse(at.snapshotsJson || "[]") } catch (e) { return [] } }
    readonly property var cfg: status.config || ({})
    readonly property var appSettings: status.settings || ({})
    readonly property var envInfo: status.env || ({})
    readonly property var history: status.history || ({})
    readonly property var reminder: status.reminder || ({})
    readonly property var cairnInfo: status.cairn || ({})
    readonly property bool usingCairn: cairnInfo.using_cairn === true
    readonly property bool latchAvailable: status.latch_available === true
    readonly property bool hasPrompt: !!(promptObj && promptObj.kind)

    property string page: "overview" // overview | log | snapshots | reminder | config
    property bool sidebarShown: true
    readonly property bool anySheet: promptSheet.visible || runOptionsSheet.visible || b2Sheet.visible || pruneSheet.visible || settingsSheet.visible || confirm.visible

    Binding { target: Theme; property: "mode"; value: win.appSettings.appearance || "auto" }

    onPromptObjChanged: {
        if (promptObj && promptObj.kind) {
            win.bringToFront()
            promptSheet.openPrompt(promptObj)
        } else if (promptSheet.visible) {
            promptSheet.close()
        }
    }

    Component.onCompleted: {
        try { Theme.hearth = JSON.parse(at.env("AUTOTAKEOUT_HEARTH") || "{}") || {} } catch (e) {}
        at.setIconTheme(Theme.dark)
        at.start()
        if (testing) testTimer.start()
    }
    Connections { target: Theme; function onDarkChanged() { at.setIconTheme(Theme.dark) } }

    function go(p) { page = p }

    // ---- Async RPC helper ----
    function api(cmd, args, done, failed) {
        Async.call(at, k => at.call(k, cmd, JSON.stringify(args || {})), r => {
            if (r && r.ok) { if (done) done(r.result) }
            else if (failed) failed(r ? r.error : "Autotakeout error")
            else toast.show(r ? r.error : "Autotakeout error", [], true)
        })
    }

    function pickFolder(current, done) {
        Async.call(at, k => at.chooseFolder(k, current || ""), r => {
            if (r && r.path) done(r.path)
            else if (r && r.error) toast.show(r.error, [], true)
        })
    }

    function pickFile(current, title, done) {
        Async.call(at, k => at.chooseFile(k, current || "", title || "Choose a File"), r => {
            if (r && r.path) done(r.path)
            else if (r && r.error) toast.show(r.error, [], true)
        })
    }

    // ---- High-level actions ----
    function startTakeout(opts) {
        api("start_takeout", opts || {}, () => {
            toast.show("Started Google Takeout run")
        })
    }
    function startBackup() {
        api("start_backup", {}, () => {
            go("log")
            toast.show("Started restic backup")
        })
    }
    function startVerify(full) {
        api("start_verify", { full: !!full }, () => {
            go("log")
            toast.show("Verifying restic backup…")
        })
    }
    function startExtract() {
        api("start_extract", {}, () => {
            go("log")
            toast.show("Extracting raw Takeout archives…")
        })
    }
    function startLogin() {
        api("start_login", {}, () => {
            toast.show("Opening Google login…")
        })
    }
    function startPrune(keepLast, dryRun) {
        api("start_prune", { keep_last: keepLast, dry_run: dryRun }, () => {
            go("log")
            toast.show(dryRun ? "Running prune dry-run preview…" : "Pruning older restic snapshots…")
        })
    }
    // Stopping cancels the run (it isn't resumed later), so ask first.
    // onConfirmed runs only after the user agrees (the prompt sheet closes
    // itself then, so Cancel leaves its question open).
    // A stopped or failed Takeout run is kept and continued by Start.
    readonly property string startLabel: runState.resumable ? "Resume Takeout Run" : "Start Takeout Run"

    function stopRun(onConfirmed) {
        const takeout = runState.kind === "takeout"
        confirmSheet(
            "Stop " + (runState.label || "this run") + "?",
            takeout
                ? "Autotakeout stops now and won't continue by itself. Archives already downloaded are kept: Resume Takeout Run picks up from there."
                : "The running operation stops now.",
            "Stop Run",
            () => {
                if (onConfirmed) onConfirmed()
                api("stop_run", {}, () => toast.show("Stopping current run…"))
            })
    }
    function checkGmailNow() {
        api("check_gmail_now", {}, () => toast.show("Checking Gmail now…"))
    }
    function mountSnapshot(snapId) {
        api("mount_snapshot", { snapshot: snapId || "" }, () => toast.show("Mounting restic snapshot…"))
    }
    function unmountSnapshot() {
        api("unmount_snapshot", {}, () => toast.show("Unmounting snapshot…"))
    }
    function openCairn(page, id) {
        let p = page || ""
        let targetId = id || ""
        if (p === "" && targetId === "") {
            if (cairnInfo.effective_plan_id) {
                p = "plan"; targetId = cairnInfo.effective_plan_id
            } else if (cairnInfo.effective_repo_id) {
                p = "repo"; targetId = cairnInfo.effective_repo_id
            }
        }
        at.openCairn(p, targetId)
    }
    function setupCairnPlan(repoId) {
        api("setup_cairn_plan", { repo_id: repoId || cairnInfo.effective_repo_id || "" }, r => {
            toast.show("Linked \"Google Takeout\" plan in Cairn (" + (r.repo_id || "") + ")")
        })
    }
    function syncReminderTimer() {
        api("sync_reminder_timer", {}, r => {
            const w = (r && r.warnings) ? r.warnings.length : 0
            toast.show(r && r.enabled ? ("Synced monthly reminder timer" + (w ? " (with warnings)" : "")) : "Disabled monthly reminder timer")
        })
    }
    function snoozeReminder(days) {
        api("snooze_reminder", { days: days }, () => toast.show("Snoozed reminder for " + days + " day" + (days === 1 ? "" : "s")))
    }
    function openLatch(autotypeQuery, passwordOnly) {
        at.openLatch(autotypeQuery || "", passwordOnly === true)
    }
    function openRunOptions() { runOptionsSheet.openSheet() }
    function openB2Secrets() { b2Sheet.openSheet() }
    function openPruneSheet() { pruneSheet.openSheet() }
    function confirmSheet(title, message, okText, run) { confirm.ask(title, message, okText, run) }

    // ---- Global Menu Bar (Hearth desktop shell) + In-window AppMenu ----
    readonly property var menuModel: [
        {
            title: "Autotakeout",
            items: [
                { id: "about", text: "About Autotakeout", icon: "help-about" },
                { separator: true },
                { id: "settings", text: "Settings…", shortcut: "Ctrl+,", icon: "configure|preferences-system" },
                { separator: true },
                { id: "hide", text: "Hide to Tray", shortcut: "Ctrl+W", icon: "window-minimize" },
                { id: "quit", text: "Quit Autotakeout", shortcut: "Ctrl+Q", icon: "application-exit" }
            ]
        },
        {
            title: "Takeout",
            items: [
                { id: "start", text: win.startLabel, shortcut: "Ctrl+Shift+R", enabled: !win.runState.active, icon: "media-playback-start" },
                { id: "customrun", text: "Custom Run…", enabled: !win.runState.active, icon: "configure" },
                { id: "checknow", text: "Check Gmail Now", enabled: win.runState.waiting_email === true, icon: "view-refresh" },
                { id: "stop", text: "Stop Current Run", enabled: win.runState.active === true, icon: "media-playback-stop" },
                { separator: true },
                { id: "backup", text: "Back Up Merged Output", enabled: !win.runState.active, icon: "document-save" },
                { id: "verify", text: "Verify Restic Backup", enabled: !win.runState.active, icon: "security-high" },
                { id: "login", text: "Log In to Google…", enabled: !win.runState.active, icon: "dialog-password" },
                { separator: true },
                { id: "cairn", text: "Open in Cairn", enabled: win.cairnInfo.available === true, icon: "drive-harddisk|folder-cloud" },
                { id: "latch", text: "Open Latch Password Manager", enabled: win.latchAvailable, icon: "dialog-password|object-locked" }
            ]
        },
        {
            title: "View",
            items: [
                { id: "overview", text: "Overview", shortcut: "Ctrl+1", checkable: true, checked: win.page === "overview", icon: "go-home" },
                { id: "log", text: "Live Output", shortcut: "Ctrl+2", checkable: true, checked: win.page === "log", icon: "utilities-terminal" },
                { id: "snapshots", text: "Snapshots", shortcut: "Ctrl+3", checkable: true, checked: win.page === "snapshots", icon: "drive-harddisk" },
                { id: "reminder", text: "Monthly Reminder", shortcut: "Ctrl+4", checkable: true, checked: win.page === "reminder", icon: "clock" },
                { id: "config", text: "Configuration", shortcut: "Ctrl+5", checkable: true, checked: win.page === "config", icon: "configure" },
                { separator: true },
                { id: "refresh", text: "Refresh Status", shortcut: "F5", icon: "view-refresh" },
                { id: "sidebar", text: "Show Sidebar", shortcut: "Ctrl+Alt+S", checkable: true, checked: win.sidebarShown, icon: "view-sidetree" }
            ]
        }
    ]

    function menuAction(id) {
        switch (id) {
        case "about": toast.show("Autotakeout — Google Takeout & restic backup GUI for Hearth"); break
        case "settings": settingsSheet.openSettings(); break
        case "hide": hideToTray(); break
        case "quit": at.quitApp(); break
        case "start": startTakeout({}); break
        case "customrun": openRunOptions(); break
        case "checknow": checkGmailNow(); break
        case "stop": stopRun(); break
        case "backup": startBackup(); break
        case "verify": startVerify(false); break
        case "login": startLogin(); break
        case "cairn": openCairn("", ""); break
        case "latch": openLatch(""); break
        case "overview": go("overview"); break
        case "log": go("log"); break
        case "snapshots": go("snapshots"); break
        case "reminder": go("reminder"); break
        case "config": go("config"); break
        case "refresh": at.refresh(); toast.show("Status refreshed"); break
        case "sidebar": sidebarShown = !sidebarShown; break
        }
    }

    GlobalMenuBar {
        id: globalMenu
        window: win
        model: win.menuModel
        onTriggered: id => win.menuAction(id)
    }

    AppMenu {
        id: appMenu
        model: win.menuModel
        appMenuAtEnd: true
        dark: Theme.dark
        accent: Theme.accent
        iconUrl: name => Theme.iconUrl(name, Theme.fg)
        onTriggered: id => win.menuAction(id)
    }

    // ---- Keyboard shortcuts ----
    Shortcut { sequence: "Ctrl+1"; enabled: !win.anySheet; onActivated: win.go("overview") }
    Shortcut { sequence: "Ctrl+2"; enabled: !win.anySheet; onActivated: win.go("log") }
    Shortcut { sequence: "Ctrl+3"; enabled: !win.anySheet; onActivated: win.go("snapshots") }
    Shortcut { sequence: "Ctrl+4"; enabled: !win.anySheet; onActivated: win.go("reminder") }
    Shortcut { sequence: "Ctrl+5"; enabled: !win.anySheet; onActivated: win.go("config") }
    Shortcut { sequence: "Ctrl+Shift+R"; enabled: !win.anySheet && !win.runState.active; onActivated: win.startTakeout({}) }
    Shortcut { sequence: "F5"; enabled: !win.anySheet; onActivated: win.menuAction("refresh") }
    Shortcut { sequence: "Ctrl+,"; enabled: !win.anySheet; onActivated: settingsSheet.openSettings() }
    Shortcut { sequence: "Ctrl+Alt+S"; enabled: !win.anySheet; onActivated: win.sidebarShown = !win.sidebarShown }
    Shortcut { sequence: "Ctrl+W"; enabled: !win.anySheet; onActivated: win.hideToTray() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: at.quitApp() }

    // ---- Window shell (0.001 px nudge prevents half-pixel native text artifacts) ----
    Item {
        id: root
        anchors.fill: parent
        transform: Translate { x: 0.001; y: 0.001 }

        Row {
            anchors.fill: parent

            // Left sidebar
            Rectangle {
                visible: win.sidebarShown
                width: Math.round(230 * Theme.pt)
                height: parent.height
                color: Theme.sidebar

                Item {
                    id: sideTop
                    width: parent.width
                    height: Theme.toolbarHeight
                    ChromeTitleArea { anchors.fill: parent; window: win; menuDark: Theme.dark; menuAccent: Theme.accent }
                    Row {
                        anchors.left: parent.left; anchors.leftMargin: 14
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 8
                        GIcon { name: "autotakeout|folder-cloud"; size: 20; anchors.verticalCenter: parent.verticalCenter }
                        GLabel { text: "Autotakeout"; font.pixelSize: Theme.title; font.weight: Font.DemiBold; anchors.verticalCenter: parent.verticalCenter }
                    }
                    GButton {
                        anchors.right: parent.right; anchors.rightMargin: 8
                        anchors.verticalCenter: parent.verticalCenter
                        iconName: "view-sidetree|sidebar-collapse"
                        tip: "Hide sidebar (Ctrl+Alt+S)"
                        onClicked: win.sidebarShown = false
                    }
                }
                Sidebar {
                    anchors.top: sideTop.bottom; anchors.bottom: parent.bottom
                    anchors.left: parent.left; anchors.right: parent.right
                    win: win
                }
                Rectangle {
                    anchors.right: parent.right; anchors.top: parent.top; anchors.bottom: parent.bottom
                    width: 1; color: Theme.separator
                }
            }

            // Right main pane
            Item {
                width: parent.width - (win.sidebarShown ? Math.round(230 * Theme.pt) : 0)
                height: parent.height

                // Toolbar / Title bar
                Rectangle {
                    id: toolbar
                    anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
                    height: Theme.toolbarHeight
                    color: Theme.toolbar

                    ChromeTitleArea { anchors.fill: parent; window: win; menuDark: Theme.dark; menuAccent: Theme.accent }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 14; anchors.rightMargin: 6
                        spacing: 8

                        GButton {
                            visible: !win.sidebarShown
                            iconName: "view-sidetree|sidebar-expand"
                            tip: "Show sidebar (Ctrl+Alt+S)"
                            onClicked: win.sidebarShown = true
                        }
                        GLabel {
                            font.weight: Font.DemiBold
                            font.pixelSize: Theme.title
                            text: {
                                if (win.page === "overview") return "Overview"
                                if (win.page === "log") return "Live Output"
                                if (win.page === "snapshots") return "Snapshots"
                                if (win.page === "reminder") return "Monthly Reminder"
                                if (win.page === "config") return "Configuration"
                                return "Autotakeout"
                            }
                        }

                        // Live status pill in toolbar
                        Rectangle {
                            visible: win.runState.active === true
                            height: 24; width: livePillRow.implicitWidth + 16; radius: 12
                            color: win.hasPrompt
                                   ? Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, 0.20)
                                   : Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.16)
                            Row {
                                id: livePillRow; anchors.centerIn: parent; spacing: 6
                                BusyDots { running: true; anchors.verticalCenter: parent.verticalCenter }
                                GLabel {
                                    font.pixelSize: Theme.small; font.weight: Font.DemiBold
                                    color: win.hasPrompt ? Theme.warn : Theme.accent
                                    text: win.hasPrompt ? "Action needed"
                                        : win.runState.waiting_email ? "Waiting for email"
                                        : (win.runState.phase || "Running")
                                }
                            }
                            MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: win.go("overview") }
                        }

                        Item { Layout.fillWidth: true }

                        GButton {
                            iconName: "view-refresh"
                            tip: "Refresh status (F5)"
                            onClicked: win.menuAction("refresh")
                        }
                        GButton {
                            iconName: "configure|preferences-system"
                            tip: "App Settings (Ctrl+,)"
                            onClicked: settingsSheet.openSettings()
                        }
                        MacMenuButton {
                            id: menuBtn
                            menu: appMenu
                            dark: Theme.dark
                            fg: Theme.fg
                            tip: "Menu"
                        }
                        ChromeButtons {
                            window: win
                            fg: Theme.fg
                            bg: Theme.toolbar
                        }
                    }

                    Rectangle {
                        anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.right: parent.right
                        height: 1; color: Theme.separator
                    }
                }

                // Active view container
                Item {
                    anchors.top: toolbar.bottom; anchors.bottom: parent.bottom
                    anchors.left: parent.left; anchors.right: parent.right

                    OverviewView { anchors.fill: parent; visible: win.page === "overview"; win: win }
                    LogView { anchors.fill: parent; visible: win.page === "log"; win: win }
                    SnapshotsView { anchors.fill: parent; visible: win.page === "snapshots"; win: win }
                    ReminderView { anchors.fill: parent; visible: win.page === "reminder"; win: win }
                    ConfigView { anchors.fill: parent; visible: win.page === "config"; win: win }
                }
            }
        }

        // Window hairline outline + resize edges
        Rectangle {
            anchors.fill: parent; color: "transparent"
            border.color: Theme.glassEdge; border.width: 1
        }
        ChromeResizeEdges { anchors.fill: parent; window: win }
    }

    // ---- Modal Sheets & Toast ----
    PromptSheet { id: promptSheet; win: win }
    RunOptionsSheet { id: runOptionsSheet; win: win }
    B2SecretsSheet { id: b2Sheet; win: win }
    PruneSheet { id: pruneSheet; win: win }
    SettingsSheet { id: settingsSheet; win: win }
    ConfirmSheet { id: confirm }
    Toast {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        z: 500
    }

    // ---- Headless screenshot & UI test automation (`--screenshot FILE`, `AUTOTAKEOUT_TEST=...`) ----
    readonly property string shotPath: at.env("AUTOTAKEOUT_SCREENSHOT")
    readonly property string testSteps: at.env("AUTOTAKEOUT_TEST")
    readonly property bool testing: shotPath !== "" || testSteps !== ""
    property var pendingSteps: []

    Timer {
        id: testTimer
        interval: 600
        onTriggered: {
            if (!win.status.config) { testTimer.restart(); return }
            pendingSteps = win.testSteps ? win.testSteps.split(";").map(s => s.trim()).filter(s => s.length > 0) : []
            stepRunner.start()
        }
    }
    Timer {
        id: stepRunner
        interval: 260; repeat: true
        onTriggered: {
            if (pendingSteps.length === 0) {
                stepRunner.stop()
                if (win.shotPath !== "") {
                    at.grabWindows(win.shotPath)
                    at.quitApp()
                }
                return
            }
            const step = pendingSteps.shift()
            if (step.startsWith("page=")) {
                win.go(step.slice(5))
            } else if (step === "light") {
                Theme.mode = "light"
            } else if (step === "dark") {
                Theme.mode = "dark"
            } else if (step === "sheet=settings") {
                settingsSheet.openSettings()
            } else if (step === "sheet=prompt_latch") {
                promptSheet.openPrompt({
                    kind: "password",
                    title: "Google Password Required",
                    message: "Google is asking to re-authenticate before downloading your Takeout archive. Your password is used once and never stored.",
                    secret: true
                })
            } else if (step === "stop") {
                win.stopRun()
            } else if (step.startsWith("shot=")) {
                at.grabWindows(step.slice(5))
            }
        }
    }
}
