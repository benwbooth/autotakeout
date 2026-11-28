import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Monthly reminder schedule & systemd --user timer management.
Item {
    id: rv
    property var win
    property bool saving: false
    property string unitPreview: ""
    property string unitPreviewTitle: ""

    function syncFields() {
        const s = rv.win.appSettings
        enSwitch.checked = s.reminder_enabled !== false
        intervalField.text = String(s.reminder_interval_days || 30)
        timeField.text = s.reminder_time || "10:00"
        autoSyncSwitch.checked = s.auto_sync_timer !== false
    }

    onVisibleChanged: if (visible) syncFields()
    Connections {
        target: rv.win
        function onStatusChanged() { if (rv.visible && !rv.saving) rv.syncFields() }
    }

    function saveReminder() {
        saving = true
        const base = Object.assign({}, rv.win.appSettings)
        base.reminder_enabled = enSwitch.checked
        base.reminder_interval_days = Math.max(1, Math.min(365, parseInt(intervalField.text) || 30))
        base.reminder_time = timeField.text.trim() || "10:00"
        base.auto_sync_timer = autoSyncSwitch.checked
        rv.win.api("save_settings", { settings: base }, () => {
            rv.saving = false
            rv.win.toast.show(base.reminder_enabled ? "Monthly reminder saved & timer synced" : "Monthly reminder paused")
        }, err => {
            rv.saving = false
            rv.win.toast.show(err, [], true)
        })
    }

    function inspectUnit(title, path) {
        rv.unitPreviewTitle = title
        rv.win.api("read_unit_file", { path: path }, r => {
            rv.unitPreview = (r && r.content) ? r.content : ""
        })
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

            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    GLabel { Layout.fillWidth: true; text: "Monthly Reminder"; font.pixelSize: Theme.large; font.weight: Font.DemiBold }
                    GLabel {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                        font.pixelSize: Theme.small
                        color: Theme.fgSecondary
                        text: "Uses a lightweight systemd --user timer (Persistent=true) so you're reminded even if your machine was asleep."
                    }
                }
                PushButton {
                    text: "Test Notification"
                    tip: "Send a test Hearth desktop notification right now"
                    onClicked: rv.win.api("test_reminder_notification", {}, () => rv.win.toast.show("Sent test reminder notification"))
                }
                PushButton {
                    text: "Sync Timer"
                    onClicked: rv.win.syncReminderTimer()
                }
            }

            // Status summary card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: stCol.implicitHeight + 24
                radius: Theme.glassRadius
                color: Theme.field
                border.color: rv.win.reminder.due ? Qt.rgba(Theme.warn.r, Theme.warn.g, Theme.warn.b, 0.55) : Theme.separator

                ColumnLayout {
                    id: stCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        Rectangle {
                            width: 10; height: 10; radius: 5
                            color: !rv.win.reminder.enabled ? Theme.fgTertiary
                                 : rv.win.reminder.due ? Theme.warn
                                 : Theme.good
                        }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 2
                            GLabel {
                                font.weight: Font.DemiBold
                                text: rv.win.reminder.summary_text || "Monthly reminder"
                            }
                            GLabel {
                                font.pixelSize: Theme.small; color: Theme.fgSecondary
                                text: {
                                    const parts = []
                                    parts.push(rv.win.reminder.timer_active ? "systemd timer: active" : (rv.win.reminder.timer_installed ? "systemd timer: installed" : "systemd timer: not synced"))
                                    if (rv.win.reminder.next_timer_run) parts.push("Next check: " + rv.win.reminder.next_timer_run)
                                    return parts.join("  ·  ")
                                }
                            }
                        }
                        PushButton {
                            visible: rv.win.reminder.snoozed === true
                            text: "Clear Snooze"
                            onClicked: rv.win.api("clear_snooze", {}, () => rv.win.toast.show("Snooze cleared"))
                        }
                        PushButton {
                            visible: rv.win.reminder.due === true
                            text: "Snooze 3 Days"
                            onClicked: rv.win.snoozeReminder(3)
                        }
                        PushButton {
                            visible: rv.win.reminder.due === true
                            text: "Snooze 1 Week"
                            onClicked: rv.win.snoozeReminder(7)
                        }
                    }
                }
            }

            // Reminder schedule configuration card
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: formCol.implicitHeight + 28
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator

                ColumnLayout {
                    id: formCol
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 14

                    RowLayout {
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 1
                            GLabel { Layout.fillWidth: true; text: "Enable Monthly Reminder"; font.weight: Font.DemiBold }
                            GLabel { Layout.fillWidth: true; wrapMode: Text.WordWrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Send a Hearth notification when your last Takeout backup is older than the interval below." }
                        }
                        GSwitch { id: enSwitch }
                    }

                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 1
                            GLabel { Layout.fillWidth: true; text: "Remind Every (Days)"; font.weight: Font.DemiBold }
                            GLabel { Layout.fillWidth: true; wrapMode: Text.WordWrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Default is 30 days (once a month). Resets automatically after each completed Takeout backup." }
                        }
                        Row {
                            spacing: 6
                            Repeater {
                                model: [14, 30, 60]
                                GButton {
                                    required property int modelData
                                    text: modelData + "d"
                                    flat: false
                                    capsule: true
                                    checked: parseInt(intervalField.text) === modelData
                                    onClicked: intervalField.text = String(modelData)
                                }
                            }
                            GField {
                                id: intervalField
                                width: 64
                                horizontalAlignment: Text.AlignHCenter
                                text: "30"
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 1
                            GLabel { Layout.fillWidth: true; text: "Daily Check Time (24h HH:MM)"; font.weight: Font.DemiBold }
                            GLabel { Layout.fillWidth: true; wrapMode: Text.WordWrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Time of day when the systemd timer checks whether a monthly export is due." }
                        }
                        GField {
                            id: timeField
                            width: 92
                            horizontalAlignment: Text.AlignHCenter
                            placeholderText: "10:00"
                            text: "10:00"
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 1
                            GLabel { Layout.fillWidth: true; text: "Auto-sync systemd --user Timer"; font.weight: Font.DemiBold }
                            GLabel { Layout.fillWidth: true; wrapMode: Text.WordWrap; elide: Text.ElideNone; font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Keep ~/.config/systemd/user/autotakeout-reminder.timer updated automatically." }
                        }
                        GSwitch { id: autoSyncSwitch }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8
                        Item { Layout.fillWidth: true }
                        PushButton {
                            text: rv.saving ? "Saving…" : "Save Reminder Settings"
                            primary: true
                            enabled: !rv.saving
                            onClicked: rv.saveReminder()
                        }
                    }
                }
            }

            // Unit file inspection
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 8
                RowLayout {
                    Layout.fillWidth: true
                    GLabel { Layout.fillWidth: true; text: "Systemd User Units"; font.pixelSize: Theme.title; font.weight: Font.DemiBold }
                    GButton {
                        text: "Inspect .timer"
                        onClicked: rv.inspectUnit("autotakeout-reminder.timer", rv.win.reminder.timer_file || "")
                    }
                    GButton {
                        text: "Inspect .service"
                        onClicked: rv.inspectUnit("autotakeout-reminder.service", rv.win.reminder.service_file || "")
                    }
                }
                Rectangle {
                    visible: rv.unitPreview !== ""
                    Layout.fillWidth: true
                    implicitHeight: unitText.implicitHeight + 24
                    radius: Theme.glassRadius
                    color: Theme.dark ? "#151517" : "#f5f5f7"
                    border.color: Theme.separator
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 6
                        GLabel { text: rv.unitPreviewTitle; font.pixelSize: Theme.small; font.weight: Font.DemiBold; color: Theme.fgSecondary }
                        GLabel {
                            id: unitText
                            Layout.fillWidth: true
                            font.family: Theme.mono
                            font.pixelSize: Theme.small
                            wrapMode: Text.WordWrap
                            elide: Text.ElideNone
                            text: rv.unitPreview
                        }
                    }
                }
            }
        }
    }
}
