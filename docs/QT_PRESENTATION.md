# Qt-Präsentationsadapter für eigene Fachansichten

Stand 10.12.2026, SimBackend 0.8.0, Teilschritt 4f. Die reguläre SEN-Session-Anbindung aus 4e ist einschließlich sen-session-integration vom Benutzer für 1359bf7 bestätigt. Dieser Schritt ergänzt ein lesendes Qt-Modell und seine Zustellung. Er setzt keine Produkt-FOMs voraus und zieht die weiterhin offenen Steuerungsverträge nicht vor.

## Anforderung und Grenze

Die GUI soll aufbereitete eigene Ansichten anzeigen und von Backend, Quellenkorrelation und FOM-Versionen unabhängig bleiben. Ein Qt-Modell darf deshalb keine Session steuern oder Roh-Bewegungsbeobachtungen selbst aggregieren. Außerdem sollen neue Standardfelder keine zweite manuell gepflegte Rollenliste erfordern.

| Bibliothek | Verantwortung | Abhängigkeiten |
|---|---|---|
| sim::presentation_api | Eigene MotionWorkspaceView mit getrennter Beobachtung/Planung, Sink und erzeugte Feldbesucher | Eigene Fachwerte; ohne Qt/SEN |
| sim::application | Zuordnung, Auswahl, Planung und synchroner Aufbau der eigenen Ansicht | Eigene Verträge; ohne Qt/SEN |
| sim::qt_support | Gemeinsam verwendete typisierte Kanalmechanik im detail-Namensraum | QtCore; keine Fach- oder Backendtypen |
| sim::qt_presentation | MotionWorkspaceModel und threadfähige Präsentationssenke | presentation_api, QtCore; Kanalmechanik privat |
| sim-qt-presentation-probe | Explizite Verdrahtung von Backend, Katalog, Fachkern und Modell | Composition Root; keine konkrete Plugin-Link-Abhängigkeit |

![Qt-Modell und Bibliotheksgrenzen](architecture/diagrams/25_qt_presentation.svg)

Die vorhandene TypedQueuedEventChannel-Implementierung liegt jetzt unverändert in sim::qt_support. Technische Runtime, Bewegungsruntime und Präsentation verwenden dieselbe Mechanik über deklarierte Bibliotheksabhängigkeiten. Die Präsentation schließt keine privaten Backend-Header ein. Der detail-Vertrag ist Infrastruktur, keine fachliche SDK-Schnittstelle für Anwendungen.

Das Modell verwendet [QAbstractListModel](https://doc.qt.io/qt-6.11/qabstractlistmodel.html) und dessen [Modellprotokoll](https://doc.qt.io/qt-6.11/qabstractitemmodel.html) aus QtCore. Es benötigt weder Widgets noch QtQuick. Die sichtbare [QML-Oberfläche](QML_STUDIO.md) ist seit 0.9.0 als gesonderte optionale Bibliothek ergänzt. Fachliche Eingabeaktionen bleiben separat. Die neue Probe prüft echte Qt-Modellsignale in einer QCoreApplication; sie ist kein visueller QML-Test.

## Zustellung und Lebensdauer

1. Im späteren GUI-Thread wird MotionWorkspaceModel mit einer festen Laufkennung erzeugt. Die Anwendung holt dort einmal sink() und übergibt die eigene Präsentationssenke an MotionWorkspace.
2. Der Fachkern führt seine synchronen Operationen in seinem Anwendungsthread aus. Dessen vollständige eigene Ansicht wird durch on_motion_workspace_view übernommen. Die Senke darf aus diesem Thread angesprochen werden, auch wenn Modell und Fachkern später in verschiedenen Threads liegen.
3. Die Senke übergibt eine eigene Wertkopie an einen begrenzten Kanal. Auch bei gleichem Thread wird die Modelländerung immer eingereiht. Dadurch laufen Qt-Modellsignale nicht innerhalb des synchronen Fachkern-Callbacks.
4. Im Modellthread werden neue eigene EntityIds mit beginInsertRows/endInsertRows eingefügt und vorhandene Zeilen mit dataChanged aktualisiert. Der Zeilenindex bleibt bei Wertänderungen stabil. Alte/gleiche Revisionen, leere Identitäten und fremde Laufkennungen werden nicht eingemischt. Ein Quellenende entfernt keine Zeile: die vom Kern erzeugten veralteten Werte bleiben erhalten, die Planung bleibt getrennt.
5. Erst wenn keine Fachkern-Schreiber mehr liefern, ruft die Composition Root model.finish() auf. Dieser Aufruf schließt den Eingang und reiht den abschließenden Drain ein. Er kann auch aus einem Modellsignal angefordert werden, ohne reentrant Qt-Strukturänderungen auszulösen.
6. Nach den verbleibenden Ansichten meldet das Modell genau einmal finished und inputFinished=true. Ab dann folgen keine eigenen Zeilen-/Datenänderungen mehr. Dieser Nachweis gehört zur Qt-Anzeige; er ist ein zusätzlicher Abschluss nach dem finished der MotionSessionController.

![Ansichtszustellung und Qt-Modellabschluss](architecture/diagrams/26_qt_model_delivery.svg)

Die aktuelle End-to-End-Probe betreibt Fachkern, Motion-Runtime und Modell im selben Qt-Hauptthread. Die normale Session-Ausführung und der Testquellen-Thread bleiben bestehen. Der Präsentationsadapter erzeugt keinen weiteren Thread. Ein eigener Test liefert zusätzlich aus einem fremden C++-Thread und prüft die Modelländerungen im Qt-Thread.

Alle Modellmethoden und die Zerstörung gehören in den Modellthread. Die gehaltene Präsentationssenke darf das Modell überleben: dessen Destruktor schließt den Kanal unter demselben Mutex wie publish; spätere Veröffentlichungen greifen nicht mehr auf den zerstörten QObject-Kontext zu. Ein unmittelbarer Destruktor verwirft wartende Ansichten und sendet kein finished. Aus Qt-Modell-Struktursignalen das Modell nicht direkt zerstören oder reentrant mutieren; für Zerstörung deleteLater verwenden. Signalhandler lassen keine Exceptions nach Qt entweichen.

## Rollen und Feldabbildung

Eine Zeile repräsentiert eine eigene EntityId innerhalb des festen Laufs. Sie bestätigt allein keine Existenz in der SE. Das Modell ist lesend; setData ist keine Steueroperation.

| Rolle | Inhalt |
|---|---|
| entityId, runId, label | Eigene Identität, Lauf und Anzeigename |
| observed | Feldname auf Metadaten und beobachteten Wert: value, state, unit, type; vorhandene Herkunft mit sourceId und observedAtMs |
| planned | Dieselben ausdrücklich deklarierten Ansichtsfeldnamen auf value, unit und type; ohne Beobachtungsstatus |
| hasPlan, planOrigin | Plan vorhanden; Katalog-/Eintragskennung und dessen Revision |
| revision | Revision der gesamten eigenen Workspace-Ansicht als dezimaler Text |

Beispielzugriff für einen späteren QML-Delegate: observed.altitude_msl_m.value, observed.altitude_msl_m.state und planned.altitude_msl_m.value. state ist available, stale oder unavailable. Ein fehlender Wert ist ein ungültiger QVariant, keine erfundene Null. Ohne Plan bleiben die geplanten Feldwerte leer; hasPlan unterscheidet den fehlenden Plan von einem Plan mit fehlenden Feldern. Geopositionen enthalten latitudeDeg und longitudeDeg.

Revisionen, Zeitstempel in Millisekunden und int64-Fachwerte werden als dezimaler Text ausgegeben, damit eine spätere JavaScript-Anzeige keine Ganzzahlpräzision oberhalb 2^53 verliert. Reelle Werte bleiben double, bool bleibt bool, Text bleibt QString. Enumwerte werden als numerischer Code übertragen; eine spätere benutzerfreundliche Beschriftung benötigt eine ausdrückliche Zuordnung.

Die erzeugte MotionViewFields besucht beobachtete Ansichtsfelder und reine Planwerte mit demselben deklarierten Ansichtsnamen. Die Konvertierung im Qt-Adapter ist pro Werttyp implementiert. Ein zusätzliches Standardfeld durchläuft daher Schema, Fachkern und Qt-Map ohne Feldliste im Modell. Die Erweiterungsprobe ergänzt vertical_speed_mps mit dem Ansichtsnamen climb_rate_mps: beobachtet 3 m/s, nach Quellenende stale, geplant 7 m/s. Sie übersetzt den unveränderten Produktionsadapter gegen diese erweiterten Typen.

Das ist eine ausgewählte Qt-Darstellung eigener typisierter C++-Verträge. QVariantMaps werden nicht zum Datenmodell des Fachkerns. Ein neues Feld wird transportiert; die QML-Feldertabelle zeigt es automatisch. Seine hervorgehobene Platzierung bleibt eine UI-Entscheidung.

## Grenzen und Überlast

Die Kapazität begrenzt wartende vollständige Ansichten, nicht Bytes, Zeilenanzahl oder Gesamtarbeit im GUI-Thread. Normal werden höchstens 64 Ansichten pro Zustellung verarbeitet. Der finale Drain ist vom Budget ausgenommen. Es gibt noch kein zeitliches Coalescing und keine Bildratenbegrenzung. Rollen-Maps werden beim Update aufgebaut und beim Lesen implizit geteilt; Kopier-/Konvertierungskosten bleiben proportional zur Feldzahl. Die Modellzeilen wachsen bis zur Modellzerstörung; Entity-Löschung und Laufwechsel sind noch eigene Schritte.

Bei Überlast verwirft der gemeinsame Kanal seinen Puffer und schließt. deliveryFailed wird dauerhaft sichtbar gesetzt; das Modell behält nur den zuletzt angezeigten Stand. Die darin gespeicherten fachlichen Feldstatus werden nicht künstlich verändert. SE Studio behandelt deliveryFailed als gestörte Anzeige; andere Oberflächen müssen dies ebenfalls auswerten. Die Anwendung kann daraufhin ihr Backend stoppen; der Präsentationsadapter selbst kennt dieses nicht. finished bedeutet abgeschlossener Transport, nicht automatisch Erfolg; deliveryFailed ist zusätzlich auszuwerten.

Ein atomarer Ablehnungsmerker bewahrt den Fehler auch dann, wenn finish den eingereihten Überlast-Callback überholt. Die verbleibenden Queued Connections sind keine Bestätigung beliebiger nachgelagerter Verarbeitung. Persistenz, verlustfreie Historie, Echtzeit und unbegrenzte Skalierbarkeit werden nicht zugesagt.

## Nachvollziehen und erweitern

Im bestehenden Qt- oder SEN-Dev-Container:

~~~bash
bash scripts/build.sh gcc12-debug
./build/gcc12-debug/bin/sim-qt-presentation-probe \
  ./build/gcc12-debug/plugins/libsim_motion_test.so examples/scenario-catalog.json
~~~

Die Probe liest den echten JSON-Katalog, lädt das reguläre Qt-Testbackend und verbindet dessen Bewegungsport mit MotionApplication/MotionWorkspace. Sie zeigt im Qt-Modell zuletzt beobachtet 1.570 m stale und unabhängig geplant 1.200 m. Die Zuordnung des Testobjekts zum Katalogeintrag ist ausdrücklich eine Demo-Konfiguration, keine allgemeine Produktkorrelation. Im SEN-Container bleibt gcc12-sen-debug der vollständige Regressionstest.

qt-presentation-contract prüft Zeilensignale, Rollen, fremden Lieferthread, vollständigen Abschluss, alte/fremde Ansichten, Präzision, Überlast sowie eine Senke nach Modellzerstörung. qt-presentation-probe prüft die End-to-End-Verdrahtung. schema-qt-field-addition prüft die echte Feldaddition ohne Modell-/Adapteränderung.

SDK-Verbrauch: find_package(SimBackend 0.9 CONFIG REQUIRED) und sim::qt_presentation; Verbraucher und Plugins neu bauen. Qt bleibt 6.11.2, SEN bleibt 0.7.1; ein SEN-SDK-Neubau ist nicht nötig.
