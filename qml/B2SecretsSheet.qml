import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Securely store Backblaze B2 Application Key ID and Key in secrets.json (0600).
Sheet {
    id: sh
    property var win
    property bool saving: false

    title: "Backblaze B2 Credentials"
    message: "Stored with 0600 permissions in ~/.local/state/autotakeout/secrets.json for unattended restic backups."
    width: Math.min(parent ? parent.width - 40 : 480, Math.round(440 * Theme.pt))

    function openSheet() {
        keyIdField.text = ""
        keyField.text = ""
        saving = false
        open()
        Qt.callLater(() => keyIdField.forceActiveFocus())
    }

    function save() {
        saving = true
        sh.win.api("save_b2_secrets", {
            key_id: keyIdField.text.trim(),
            key: keyField.text.trim()
        }, () => {
            sh.saving = false
            keyIdField.text = ""
            keyField.text = ""
            sh.close()
            sh.win.toast.show("Saved Backblaze B2 credentials")
        }, err => {
            sh.saving = false
            sh.win.toast.show(err, [], true)
        })
    }

    ColumnLayout {
        width: parent.width
        spacing: 10
        ColumnLayout {
            Layout.fillWidth: true; spacing: 3
            GLabel { text: "Application Key ID"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
            GField { id: keyIdField; Layout.fillWidth: true; placeholderText: "005..." }
        }
        ColumnLayout {
            Layout.fillWidth: true; spacing: 3
            GLabel { text: "Application Key"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
            GField {
                id: keyField
                Layout.fillWidth: true
                echoMode: TextInput.Password
                placeholderText: "K005..."
                Keys.onReturnPressed: if (keyIdField.text.trim() && keyField.text.trim()) sh.save()
            }
        }
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            PushButton {
                visible: sh.win.latchAvailable === true
                text: "Open Latch"
                onClicked: sh.win.openLatch("")
            }
            Item { Layout.fillWidth: true }
            PushButton { text: "Cancel"; onClicked: sh.close() }
            PushButton {
                text: sh.saving ? "Saving…" : "Save Keys"
                primary: true
                enabled: !sh.saving && keyIdField.text.trim().length > 0 && keyField.text.trim().length > 0
                onClicked: sh.save()
            }
        }
    }
}
