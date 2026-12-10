import QtQuick
import QtQuick.Layouts
import "Ui.js" as Ui

Rectangle {
    id: row
    required property string fieldKey
    required property var observed
    required property var planned
    property bool displayFault: false
    implicitHeight: 58
    color: "transparent"
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Ui.line
    }
    RowLayout {
        anchors.fill: parent
        spacing: 12
        Text {
            text: Ui.name(row.fieldKey)
            color: Ui.text
            font.pixelSize: 13
            Layout.fillWidth: true
            elide: Text.ElideRight
        }
        ColumnLayout {
            Layout.preferredWidth: 175
            spacing: 3
            Text {
                text: Ui.format(row.observed, row.fieldKey === "position_wgs84" ? 4 : 0) + " " + Ui.unit(row.fieldKey,
                                                                                                         row.observed)
                color: row.displayFault ? Ui.muted : Ui.color(row.observed.state)
                font.pixelSize: 13
            }
            Text {
                text: row.displayFault ? "Anzeige unterbrochen" : Ui.stateText(row.observed.state)
                color: Ui.muted
                font.pixelSize: 10
            }
        }
        Text {
            Layout.preferredWidth: 125
            text: Ui.format(row.planned, 0) + " " + Ui.unit(row.fieldKey, row.planned)
            color: Ui.text
            font.pixelSize: 13
        }
    }
}
