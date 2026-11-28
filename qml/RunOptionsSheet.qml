import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Custom Takeout Run options sheet (one-off CLI flag overrides).
Sheet {
    id: sh
    property var win
    title: "Custom Takeout Run"
    message: "Choose one-off options for this run. Saved defaults remain unchanged."
    width: Math.min(parent ? parent.width - 40 : 480, Math.round(440 * Theme.pt))

    function openSheet() {
        newExportCheck.checked = false
        forceLoginCheck.checked = false
        forceCleanCheck.checked = false
        skipExtractCheck.checked = false
        skipResticCheck.checked = false
        open()
    }

    ColumnLayout {
        width: parent.width
        spacing: 10
        GCheck {
            id: newExportCheck
            text: "Force brand-new export (--new-export)"
            tip: "Ignore any earlier Takeout email and request a fresh export now"
        }
        GCheck {
            id: forceLoginCheck
            text: "Force browser Google login first (--force-login)"
            tip: "Open the dedicated browser profile to sign in before checking Gmail"
        }
        GCheck {
            id: forceCleanCheck
            text: "Delete old raw archives without prompting (--force)"
        }
        GCheck {
            id: skipExtractCheck
            text: "Download only — skip extraction (--skip-extract)"
        }
        GCheck {
            id: skipResticCheck
            text: "Skip restic backup after merge (--no-restic)"
        }
        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Item { Layout.fillWidth: true }
            PushButton { text: "Cancel"; onClicked: sh.close() }
            PushButton {
                text: "Start Run"
                primary: true
                onClicked: {
                    sh.close()
                    sh.win.startTakeout({
                        new_export: newExportCheck.checked,
                        force_login: forceLoginCheck.checked,
                        force_clean_raw: forceCleanCheck.checked,
                        skip_extract: skipExtractCheck.checked,
                        skip_restic: skipResticCheck.checked
                    })
                }
            }
        }
    }
}
