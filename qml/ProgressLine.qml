import QtQuick
import QtQuick.Layouts

// A labelled progress bar: name on the left, status on the right, and a thin
// bar below. fraction < 0 shows an indeterminate quarter bar.
ColumnLayout {
    id: pl
    property string label: ""
    property string status: ""
    property real fraction: -1
    property bool mono: false
    spacing: 5

    RowLayout {
        Layout.fillWidth: true
        GLabel {
            Layout.fillWidth: true
            font.pixelSize: Theme.small
            font.family: pl.mono ? Theme.mono : font.family
            elide: Text.ElideMiddle
            text: pl.label
        }
        GLabel {
            font.pixelSize: Theme.small
            color: Theme.fgSecondary
            text: pl.status
        }
    }
    Rectangle {
        Layout.fillWidth: true
        height: 6; radius: 3
        color: Theme.separator
        Rectangle {
            height: parent.height; radius: 3
            color: Theme.accent
            width: pl.fraction < 0 ? parent.width * 0.25
                 : Math.max(pl.fraction > 0 ? 8 : 0, parent.width * Math.min(1, pl.fraction))
            Behavior on width { enabled: !Theme.reduceMotion; NumberAnimation { duration: 180 } }
        }
    }
}
