import QtQuick
import QtQuick.Layouts
import "Ui.js" as Ui

Rectangle {
    id: card
    required property string title
    required property string unit
    required property var observed
    required property var planned
    property bool displayFault: false
    property string valueObjectName: ""
    property string planObjectName: ""
    implicitHeight: 180
    color: Ui.raised
    radius: 12
    border.color: Ui.line

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 10
        Text {
            text: card.title
            color: Ui.muted
            font.pixelSize: 13
            Layout.fillWidth: true
            elide: Text.ElideRight
        }
        RowLayout {
            Layout.fillWidth: true
            Text {
                objectName: card.valueObjectName
                text: Ui.format(card.observed, 0)
                color: card.displayFault ? Ui.muted : Ui.color(card.observed.state)
                font.pixelSize: 34
                font.weight: Font.DemiBold
            }
            Text {
                text: card.unit
                color: Ui.muted
                font.pixelSize: 13
                Layout.alignment: Qt.AlignBottom
                bottomPadding: 7
            }
            Item {
                Layout.fillWidth: true
            }
        }
        Text {
            text: card.displayFault ? "Anzeige unterbrochen" : Ui.stateText(card.observed.state)
            color: Ui.muted
            font.pixelSize: 12
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Ui.line
        }
        RowLayout {
            Text {
                text: "Planung"
                color: Ui.muted
                font.pixelSize: 12
            }
            Item {
                Layout.fillWidth: true
            }
            Text {
                objectName: card.planObjectName
                text: Ui.format(card.planned, 0)
                color: Ui.text
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }
            Text {
                text: card.unit
                color: Ui.muted
                font.pixelSize: 11
            }
        }
    }
}
