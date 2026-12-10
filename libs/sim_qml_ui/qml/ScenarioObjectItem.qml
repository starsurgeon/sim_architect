import QtQuick
import "Ui.js" as Ui

Rectangle {
    id: entry
    // Rollen des eigenen Qt-Modells. Der konkrete Typ macht auch den Zugriff
    // auf den ausgewählten Listeneintrag statisch prüfbar.
    required property int index
    required property string label
    required property string entityId
    required property var observed
    required property var planned
    required property var planOrigin
    property bool selected: false
    property bool displayFault: false
    readonly property string observationState: Ui.field(observed, "altitude_msl_m").state || "unavailable"
    signal chosen
    implicitHeight: 80
    radius: 8
    color: selected ? "#253d58" : Ui.raised
    border.color: selected ? Ui.accent : "transparent"
    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8
        Text {
            text: entry.label
            width: parent.width
            elide: Text.ElideRight
            color: Ui.text
            font.pixelSize: 14
            font.weight: Font.DemiBold
        }
        Text {
            text: entry.displayFault ? "Anzeige unterbrochen" : entry.observationState === "unavailable"
                                       ? "Nur Planung" : Ui.stateText(entry.observationState)
            color: entry.displayFault ? Ui.muted : Ui.color(entry.observationState)
            font.pixelSize: 11
        }
    }
    MouseArea {
        anchors.fill: parent
        onClicked: entry.chosen()
    }
}
