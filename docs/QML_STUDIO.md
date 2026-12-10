# QML-Oberfläche: SE Studio

Stand 10.12.2026, SimBackend 0.9.0, Teilschritt 4g. Die Qt-Präsentationsbasis 4f ist für c803aef vom Benutzer bestätigt. SE Studio zeigt nun den vollständigen Lesepfad als Desktop-Anwendung. Der erste Schnitt verwendet das vorhandene Qt-Testbackend und einen lokalen Szenariokatalog; er benötigt keine Produkt-FOM-Bindings.

## Bedienung und Bedeutung

Links stehen drei eigene Szenarioobjekte. Nach dem Start laufen zeitlich verteilte synthetische Beobachtungen für Falcon 21 ein. Seine beobachtete Höhe, sein Kurs über Grund und seine Geschwindigkeit über Grund ändern sich. Die geplanten Katalogwerte bleiben daneben sichtbar und unverändert. Falcon 34 und Survey 07 sind reine Planungseinträge: eine Katalogzeile behauptet keine Existenz in der SE.

Die drei Karten zeigen Höhe über MSL in m, Kurs über Grund in Grad und Geschwindigkeit über Grund in m/s. Die Feldertabelle darunter wird aus den deklarierten Ansichtsfeldern aufgebaut. Ein neues Standardfeld erscheint dort ohne zusätzliche QML-Rollenliste; eine neue hervorgehobene Karte bleibt eine bewusste Gestaltungsentscheidung. Die Ansicht zeigt die Herkunft der Planung. Fehlende Beobachtungen erscheinen als Strich, vorhandene als verfügbar und nach Quellenende als veraltet. Ein Zustellfehler wird zusätzlich als Fehler der gesamten Anzeige markiert.

Die Demo startet automatisch. Nach ihrem Ende bleiben zuletzt 1.570 m beobachtet und 1.200 m geplant sichtbar. Mit „Demo starten“ beginnt ein neuer Lauf mit frischem Modell und eigener Quellenlebensdauer. „Anhalten“ beendet den laufenden Demo-Lauf über die Session-Steuerung. Diese beiden Aktionen steuern ausschließlich die lokale Testquelle. Das Setzen von Flugzeugwerten, Zielwertaufträge, Erzeugen in der SE und Produktsteuerung benötigen weiterhin eigene fachliche Auftragsverträge.

## Bibliotheksgrenzen

| Baustein | Verantwortung | Grenze |
|---|---|---|
| sim::application / presentation_api | Fachliche Beobachtungs-/Planungsansicht | Eigene C++-Werte; ohne Qt/SEN |
| sim::qt_presentation | Lesendes MotionWorkspaceModel | QtCore; keine Backend-Abhängigkeit |
| sim::qml_ui | QML-Modul Sim.Ui mit Fenster und wiederverwendbaren Anzeigeelementen | Qt Quick; keine Backend-, Fachkern- oder SEN-Abhängigkeit |
| sim-studio | Composition Root und private DemoSession | Verdrahtet Katalog, Fachkern, Modell und dynamisch geladenes Testbackend |

![QML-Modul und Anwendungsverdrahtung](architecture/diagrams/27_qml_studio.svg)

DemoSession ist ein privater Anwendungscontroller. QML sieht sein Modell, Lauf-/Fehlerstatus und die drei Lebensdaueraktionen start_demo, stop_demo und request_close. Es bekommt keine Backend-Session und keine SEN-Objekte. Eine spätere Produktanwendung kann dieselbe QML-Modulgrenze mit einer anderen Verdrahtung verwenden; die Demo-Korrelation des Testobjekts zum ersten Katalogeintrag ist keine allgemeine Identitätspolitik.

Das statische QML-Modul wird in sim-studio eingebunden. Es wird in diesem Schritt noch nicht als eigenständig konsumierbares QML-SDK exportiert. Der bestehende SimBackend-SDK-Export und sim::qt_presentation bleiben unabhängig davon verwendbar. Insbesondere braucht ein reiner QtCore-Verbraucher keine QtQuick-Abhängigkeit.

## Vom Quellenereignis bis zum Bild

1. Der Testquellen-Thread erzeugt Beobachtungen in konfigurierten Zeitabständen. Seine Wartephase lässt sich beim Stoppen unterbrechen.
2. Der Session-Ausführungsthread prüft die eigenen Nachrichten. Der getrennte typisierte Bewegungsport liefert akzeptierte Ereignisse in den Thread der MotionSessionController.
3. In SE Studio ist dies der GUI-Hauptthread. Dort bindet die private DemoSession die Quelle an eine eigene EntityId und ruft den synchronen Fachkern auf. Der Kern erzeugt eine vollständige eigene Beobachtungs-/Planungsansicht.
4. Die Präsentationssenke reiht eine Wertkopie ein. Auch bei gleichem Thread ändert das Modell seine Zeilen erst im späteren Qt-Ereignisaufruf. QML reagiert auf die normalen Qt-Modellsignale.
5. Qt Quick zeichnet diese Daten. Sein Rendering ist keine zusätzliche fachliche Zustellung. Die Anwendung verwendet zunächst den Software-Renderer; weitere Qt-interne Threads hängen von Plattform und Render-Konfiguration ab.

Der bisherige Ablauf bleibt damit erhalten:

> Die Datenquelle veröffentlicht eigene Wertnachrichten über einen gepufferten Ereigniskanal. Der Session-Ausführungsthread prüft diese Nachrichten. Ein zweiter Ereigniskanal stellt die akzeptierten Nachrichten im Thread der Backend-Steuerung bereit.

Die UI ergänzt keinen weiteren eigenen Arbeitsthread. Das anfängliche Fachmodell bleibt klein und synchron. Größere Mengen, zeitliches Zusammenfassen von Ansichten, teure Projektionen und ein möglicher eigener Fachkernthread müssen später anhand gemessener Last entschieden werden; eine flüssige Anzeige für beliebige Datenmengen wird hier nicht zugesagt.

## Schließen und Fehler

![Fensterschließen und Abschlussgrenzen](architecture/diagrams/28_qml_close.svg)

Beim Schließen fängt QML den ersten Schließversuch ab und ruft request_close auf. Läuft eine Session, fordert der Anwendungscontroller deren Stopp an. Das Backend beendet und verbindet seine Produzenten. Nach dem abschließenden Quellenverlust und dem Session-finished liefert der Fachkern seine letzte Ansicht. Erst danach wird model.finish angefordert. Das Modell verarbeitet seine restlichen Ansichten und sendet finished. DemoSession meldet close_ready; nun beendet sich die Anwendung.

Die Modellbarriere bestätigt den endgültigen Qt-Datenstand. Sie garantiert kein noch vor dem Schließen physisch dargestelltes Bildschirmbild. Die Oberflächentests fordern für ihre Nachweise zusätzlich einen echten Fenster-Screenshot an. Ein schon beendeter oder noch nicht gestarteter Lauf folgt derselben Modellabschlussregel. Die Zerstörungsreihenfolge hält Backend, Fachkern, Workspace und Modell in der benötigten Lebensdauer.

Fehlt das Plugin, bleibt das Fenster mit einer konkreten Fehlermeldung bedienbar und zeigt die Katalogplanung. Ein Überlauf im Modellkanal markiert die Anzeige als gestört und stoppt die Testquelle; alte Werte werden nicht als neue Beobachtungen ausgegeben. Ein neuer Demo-Lauf erzeugt einen neuen Zustand statt einen abgeschlossenen Kanal wiederzuverwenden.

## Qt Quick im Entwicklungscontainer

Der bisherige Core-Container bleibt für Backend-Arbeit nutzbar. Für SE Studio wird zusätzlich Qt Gui, Network, Qml, Quick und QuickControls2 benötigt. scripts/build_qt.py --modules quick baut nacheinander QtBase, QtShaderTools und QtDeclarative aus offiziellen, per SHA-256 geprüften Archiven. Der ShaderTools-Compiler qsb wird auch für diese Quick-Variante beim Übersetzen benötigt. Die Software-Anzeige benötigt zur Laufzeit keine GPU-Durchreichung. Das Basic-Control-Theme ist enthalten. Ein neues öffentliches Conan-Rezept wird nicht vorausgesetzt.

Für WSLg im WSL-Projektverzeichnis:

~~~bash
docker compose -f compose.yaml -f compose.qml.yaml -f compose.wslg.yaml up -d --build
docker compose -f compose.yaml -f compose.qml.yaml -f compose.wslg.yaml exec backend-dev bash
bash scripts/build.sh gcc12-qml-debug
./build/gcc12-qml-debug/bin/sim-studio
~~~

Der WSLg-Override bindet den vorhandenen X11-Socket schreibgeschützt ein. Die Befehle setzen eine funktionierende WSLg-Anzeige mit /tmp/.X11-unix voraus. In VS Code „Dev Containers: Reopen in Container“ und die Konfiguration „SE Studio / WSLg / Qt Quick 6.11.2“ wählen. Danach steht die Debug-Konfiguration „SE Studio (QML / Linux)“ bereit. Der erste Quick-SDK-Build dauert deutlich länger als ein Anwendungsbuild; spätere Builds verwenden den Docker-Cache.

Für MobaXterm stattdessen den X-Server starten und den TCP-Anzeigepfad ohne WSLg-Override verwenden:

~~~bash
export SIM_X11_DISPLAY=host.docker.internal:0.0
docker compose -f compose.yaml -f compose.qml.yaml up -d --build
docker compose -f compose.yaml -f compose.qml.yaml exec backend-dev bash
bash scripts/build.sh gcc12-qml-debug
./build/gcc12-qml-debug/bin/sim-studio
~~~

Die Anzeigeverbindung muss vom Container zum MobaXterm-X-Server erreichbar sein. Eine gegebenenfalls angezeigte Zugriffsanfrage für diesen Client bestätigen. Der WSLg-Dev-Container ist auf den Socketpfad ausgerichtet; für MobaXterm dienen die Compose-Befehle oben als eigener Einstieg.

Wer die bisherigen SEN-Regressionen im selben Container benötigt, setzt vor dem Containerbau SIM_GUI_TARGET=development-sen-qml und verwendet gcc12-sen-qml-debug. Dies erweitert den vorhandenen SEN-Container um Qt Quick. Es ändert keine SEN-/Produktverträge. Ein neuer SEN-Quellbuild ist bei unverändertem Cache nicht erforderlich.

Ohne Container und mit vorhandenem vollständigen Qt-SDK: SIM_BUILD_QML_APP=ON konfigurieren. Die voreingestellte Option bleibt OFF. Ein Core-SDK allein führt zu einer verständlichen Konfigurationsfehlermeldung. Der App-Installationsschritt liefert Programm, Plugin und Beispielkatalog; eine eigenständige Qt-Runtime-Distribution ist damit noch nicht paketiert.

## Reproduzierbare Oberflächenprüfung

CTest ergänzt bei aktivierter UI drei Tests. Sie starten die echte C++-/QML-Anwendung mit offscreen-Plattform und Software-Rendering. Screenshots liegen im Buildverzeichnis unter qml-snapshots. Sie werden bei jedem Test neu aufgenommen.

| Test | Nachweis |
|---|---|
| qml-normal | Drei Zeilen, laufende Beobachtung bei unverändertem Plan, reine Planung, zwei Fenstergrößen, veralteter Endstand, Neustart und vorzeitiges Anhalten über QML-Schaltflächen |
| qml-close | Fensterschließen während des Betriebs; finaler Modellabschluss vor Anwendungsende |
| qml-failure | Fehlendes Backend-Plugin; sichtbare Fehlermeldung und weiterhin vorhandene Planung |

Die Tests brechen bei QML-Ladewarnungen, Laufzeitwarnungen, fehlenden Erwartungen oder Zeitüberschreitung ab. Sie prüfen außerdem eine verfügbare Schrift mit Buchstaben, Umlaut und Gedankenstrich: ein Textwert allein beweist noch keine lesbare Darstellung. Die Windows-Offscreen-Konfiguration erhält dafür den Systemschriftpfad; der Debian-GUI-Container enthält DejaVu und Fontconfig. Der Erfolgsmarker entsteht erst nach beendetem Anwendungslauf ohne QML-Warnungen. Zusätzlich prüft das erzeugte Ziel sim_qml_ui_qmllint das QML-Modul statisch. Die vorhandenen Fachkern-, Kanal-, Plugin- und Modelltests bleiben eigenständige Nachweise.

~~~bash
cmake --build --preset gcc12-qml-debug --target sim_qml_ui_qmllint
"$SIM_QT_PREFIX/bin/qmlformat" --inplace --column-width 110 --newline unix libs/sim_qml_ui/qml/*.qml
~~~

Welche Prüfungen in welcher Umgebung tatsächlich ausgeführt wurden, steht in [VALIDATION.md](../VALIDATION.md). Native Offscreen-Prüfungen ersetzen keinen ausgeführten Debian-/WSLg-/MobaXterm-Lauf. Die Benutzerbestätigung bis 4f bezieht sich auf den vorherigen Stand und wird nicht auf neue UI-Tests übertragen.
