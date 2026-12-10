pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts
import "Ui.js" as Ui

Window {
    id: window
    // Die Anwendung injiziert nur Modell und Lebensdaueraktionen. Das Modul
    // importiert weder Backend-Ports noch Datenstrukturen des Fachkerns.
    required property var sessionController
    readonly property var workspaceModel: sessionController.motionModel
    readonly property ScenarioObjectItem selectedObject: objectList.currentItem as ScenarioObjectItem
    readonly property var observed: selectedObject ? selectedObject.observed : ({})
    readonly property var planned: selectedObject ? selectedObject.planned : ({})
    readonly property bool displayFault: workspaceModel ? workspaceModel.deliveryFailed : false
    readonly property string observationState: Ui.field(observed, "altitude_msl_m").state || "unavailable"
    width: 1280
    height: 820
    minimumWidth: 960
    minimumHeight: 700
    visible: true
    color: Ui.background
    title: "SE Studio · Beobachtung und Planung"

    // Auch beim Schließen des Fensters gilt der gleiche asynchrone Shutdown.
    // Die Oberfläche hält die Eventloop bis zum letzten Modellstand offen.
    onClosing: function (close) {
        close.accepted = false;
        sessionController.request_close();
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 20
        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                spacing: 4
                Text {
                    text: "SE / STUDIO"
                    color: Ui.accent
                    font.pixelSize: 12
                    font.weight: Font.Bold
                    font.letterSpacing: 2
                }
                Text {
                    text: "Beobachtung & Planung"
                    color: Ui.text
                    font.pixelSize: 26
                    font.weight: Font.DemiBold
                }
            }
            Item {
                Layout.fillWidth: true
            }
            Button {
                objectName: "startDemo"
                text: "Demo starten"
                enabled: !window.sessionController.running
                onClicked: window.sessionController.start_demo()
            }
            Button {
                objectName: "stopDemo"
                text: "Anhalten"
                enabled: window.sessionController.running
                onClicked: window.sessionController.stop_demo()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 46
            radius: 8
            color: Ui.panel
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 16
                anchors.rightMargin: 16
                Rectangle {
                    implicitWidth: 7
                    implicitHeight: 7
                    radius: 4
                    color: window.sessionController.running ? Ui.live : Ui.muted
                }
                Text {
                    text: window.sessionController.statusText
                    color: Ui.text
                    font.pixelSize: 12
                }
                Item {
                    Layout.fillWidth: true
                }
                Text {
                    text: "LOKALE DEMONSTRATION · LESENDE ANSICHT"
                    color: Ui.muted
                    font.pixelSize: 10
                    font.letterSpacing: 1
                }
            }
        }
        Rectangle {
            visible: window.sessionController.errorText.length > 0 || window.displayFault
            Layout.fillWidth: true
            implicitHeight: 58
            radius: 8
            color: "#442a2c"
            Text {
                objectName: "errorBanner"
                anchors.fill: parent
                anchors.margins: 12
                text: window.sessionController.errorText || "Die Anzeige wurde unterbrochen."
                color: "#ffbdba"
                font.pixelSize: 12
                wrapMode: Text.WordWrap
                verticalAlignment: Text.AlignVCenter
            }
        }
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 24
            Rectangle {
                Layout.preferredWidth: 230
                Layout.fillHeight: true
                color: Ui.panel
                radius: 12
                border.color: Ui.line
                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 14
                    spacing: 16
                    RowLayout {
                        Text {
                            text: "Szenarioobjekte"
                            color: Ui.text
                            font.pixelSize: 15
                            font.weight: Font.DemiBold
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        Text {
                            text: objectList.count
                            color: Ui.muted
                            font.pixelSize: 12
                        }
                    }
                    ListView {
                        id: objectList
                        objectName: "objectList"
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        spacing: 8
                        model: window.workspaceModel
                        ScrollBar.vertical: ScrollBar {}
                        onCountChanged: {
                            if (count > 0 && currentIndex < 0)
                                currentIndex = 0;
                        }
                        delegate: ScenarioObjectItem {
                            id: scenarioItem
                            width: objectList.width
                            selected: ListView.isCurrentItem
                            displayFault: window.displayFault
                            onChosen: objectList.currentIndex = scenarioItem.index
                        }
                    }
                    Text {
                        text: "Beobachtete Werte und Katalogplanung bleiben getrennt."
                        color: Ui.muted
                        font.pixelSize: 11
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: 16
                RowLayout {
                    Layout.fillWidth: true
                    ColumnLayout {
                        spacing: 5
                        Text {
                            text: window.selectedObject ? window.selectedObject.label : "Keine Auswahl"
                            color: Ui.text
                            font.pixelSize: 23
                            font.weight: Font.DemiBold
                        }
                        Text {
                            text: "Bewegungsübersicht"
                            color: Ui.muted
                            font.pixelSize: 12
                        }
                    }
                    Item {
                        Layout.fillWidth: true
                    }
                    Text {
                        objectName: "dataStateText"
                        text: window.displayFault ? "Anzeige unterbrochen" : window.observationState
                                                    === "unavailable" ? "Nur Planung" : Ui.stateText(
                                                                            window.observationState)
                        color: window.displayFault ? Ui.stale : Ui.color(window.observationState)
                        font.pixelSize: 12
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12
                    MetricCard {
                        Layout.fillWidth: true
                        title: "Höhe über MSL"
                        unit: "m"
                        observed: Ui.field(window.observed, "altitude_msl_m")
                        planned: Ui.field(window.planned, "altitude_msl_m")
                        displayFault: window.displayFault
                        valueObjectName: "observedAltitude"
                        planObjectName: "plannedAltitude"
                    }
                    MetricCard {
                        Layout.fillWidth: true
                        title: "Kurs über Grund"
                        unit: "°"
                        observed: Ui.field(window.observed, "course_over_ground_deg")
                        planned: Ui.field(window.planned, "course_over_ground_deg")
                        displayFault: window.displayFault
                    }
                    MetricCard {
                        Layout.fillWidth: true
                        title: "Geschwindigkeit"
                        unit: "m/s"
                        observed: Ui.field(window.observed, "ground_speed_mps")
                        planned: Ui.field(window.planned, "ground_speed_mps")
                        displayFault: window.displayFault
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: Ui.panel
                    border.color: Ui.line
                    radius: 12
                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 18
                        spacing: 4
                        RowLayout {
                            Layout.fillWidth: true
                            Text {
                                text: "Datenvergleich"
                                color: Ui.text
                                font.pixelSize: 15
                                font.weight: Font.DemiBold
                                Layout.fillWidth: true
                            }
                            Text {
                                text: "BEOBACHTET"
                                color: Ui.muted
                                font.pixelSize: 10
                                Layout.preferredWidth: 175
                            }
                            Text {
                                text: "GEPLANT"
                                color: Ui.muted
                                font.pixelSize: 10
                                Layout.preferredWidth: 125
                            }
                        }
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            model: Object.keys(window.observed)
                            ScrollBar.vertical: ScrollBar {}
                            delegate: FieldRow {
                                required property string modelData
                                width: ListView.view.width
                                fieldKey: modelData
                                observed: Ui.field(window.observed, modelData)
                                planned: Ui.field(window.planned, modelData)
                                displayFault: window.displayFault
                            }
                        }
                        Text {
                            text: "Planungsquelle: " + (window.selectedObject
                                                        ? window.selectedObject.planOrigin.catalog || "—" :
                                                          "—")
                            color: Ui.muted
                            font.pixelSize: 11
                        }
                    }
                }
            }
        }
        Text {
            text: "Synthetische Messwerte · Höhe MSL / Kurs und Geschwindigkeit über Grund"
            color: Ui.muted
            font.pixelSize: 11
        }
    }
}
