import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Autotakeout App Settings: Hearth appearance, tray behavior, notifications.
Sheet {
    id: sh
    property var win
    property bool saving: false

    title: "Autotakeout Settings"
    width: Math.min(parent ? parent.width - 40 : 540, Math.round(500 * Theme.pt))

    function openSettings() {
        const s = sh.win.appSettings || {}
        const a = s.appearance || "auto"
        appSeg.current = a === "dark" ? 1 : a === "light" ? 2 : 0
        closeTraySwitch.checked = s.close_to_tray !== false
        minTraySwitch.checked = s.minimize_to_tray === true
        notifEmailSwitch.checked = s.notify_email_ready !== false
        notifAttnSwitch.checked = s.notify_attention !== false
        notifDoneSwitch.checked = s.notify_complete !== false
        notifErrSwitch.checked = s.notify_error !== false
        saving = false
        open()
    }

    function save() {
        saving = true
        const next = Object.assign({}, sh.win.appSettings, {
            appearance: appSeg.current === 1 ? "dark" : appSeg.current === 2 ? "light" : "auto",
            close_to_tray: closeTraySwitch.checked,
            minimize_to_tray: minTraySwitch.checked,
            notify_email_ready: notifEmailSwitch.checked,
            notify_attention: notifAttnSwitch.checked,
            notify_complete: notifDoneSwitch.checked,
            notify_error: notifErrSwitch.checked
        })
        sh.win.api("save_settings", { settings: next }, () => {
            sh.saving = false
            sh.close()
            sh.win.toast.show("Settings saved")
        }, err => {
            sh.saving = false
            sh.win.toast.show(err, [], true)
        })
    }

    ColumnLayout {
        width: parent.width
        spacing: 12

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Appearance"; font.weight: Font.DemiBold }
                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Follow Hearth's light/dark theme and accent color, or pick one." }
            }
            Segmented {
                id: appSeg
                model: [
                    { text: "Hearth", tip: "Match Hearth's current light/dark setting" },
                    { text: "Dark", tip: "Always dark" },
                    { text: "Light", tip: "Always light" }
                ]
                onPicked: i => appSeg.current = i
            }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Close Window to System Tray"; font.weight: Font.DemiBold }
                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Keep Autotakeout running in the Hearth menu bar while waiting for Takeout emails." }
            }
            GSwitch { id: closeTraySwitch }
        }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Minimize to System Tray"; font.weight: Font.DemiBold }
                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Hide window to the tray when minimized." }
            }
            GSwitch { id: minTraySwitch }
        }

        Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Notify When Takeout Email Arrives"; font.weight: Font.DemiBold }
                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Alert when Google sends your download links." }
            }
            GSwitch { id: notifEmailSwitch }
        }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Notify When Action Is Needed"; font.weight: Font.DemiBold }
                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Alert when Google asks for re-authentication or browser verification." }
            }
            GSwitch { id: notifAttnSwitch }
        }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Notify on Backup Completion"; font.weight: Font.DemiBold }
                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Show a summary when downloads, extraction, and restic verification finish." }
            }
            GSwitch { id: notifDoneSwitch }
        }
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true; spacing: 1
                GLabel { text: "Notify on Errors"; font.weight: Font.DemiBold }
                GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Send an urgent notification if a run fails." }
            }
            GSwitch { id: notifErrSwitch }
        }

        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Item { Layout.fillWidth: true }
            PushButton { text: "Cancel"; onClicked: sh.close() }
            PushButton { text: sh.saving ? "Saving…" : "Save Settings"; primary: true; enabled: !sh.saving; onClicked: sh.save() }
        }
    }
}
