import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Prune older restic snapshots (dry-run preview or permanent forget --prune).
Sheet {
    id: sh
    property var win

    title: "Prune Old Snapshots"
    message: "Keep the most recent N autotakeout snapshots and reclaim space from older snapshots in your restic repository."
    width: Math.min(parent ? parent.width - 40 : 480, Math.round(440 * Theme.pt))

    function openSheet() {
        keepField.text = "1"
        open()
    }

    ColumnLayout {
        width: parent.width
        spacing: 12
        RowLayout {
            Layout.fillWidth: true; spacing: 10
            GLabel { Layout.fillWidth: true; text: "Snapshots to keep (--keep-last):"; font.weight: Font.DemiBold }
            GField { id: keepField; width: 64; horizontalAlignment: Text.AlignHCenter; text: "1" }
        }
        RowLayout {
            Layout.fillWidth: true; spacing: 8
            Item { Layout.fillWidth: true }
            PushButton { text: "Cancel"; onClicked: sh.close() }
            PushButton {
                text: "Dry Run Preview"
                tip: "See which snapshots would be removed without making any changes"
                onClicked: {
                    const k = Math.max(1, parseInt(keepField.text) || 1)
                    sh.close()
                    sh.win.startPrune(k, true)
                }
            }
            PushButton {
                text: "Prune Now"
                destructive: true
                onClicked: {
                    const k = Math.max(1, parseInt(keepField.text) || 1)
                    sh.close()
                    sh.win.confirmSheet(
                        "Permanently Prune Old Snapshots?",
                        "This keeps the latest " + k + " snapshot" + (k === 1 ? "" : "s") + " and permanently deletes older snapshots and their unique data from the restic repository.",
                        "Prune Permanently",
                        () => sh.win.startPrune(k, false)
                    )
                }
            }
        }
    }
}
