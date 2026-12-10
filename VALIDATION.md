# Validierung von SE Studio, Backend und Fachkern 0.9.0

## Buildkorrektur 10.12.2026: Fontconfig und System-FreeType

Der vom Benutzer gemeldete Linux-Quick-Build brach in QtBase ab, weil Fontconfig=ON mit System-FreeType=OFF kombiniert war. Der korrigierte Linux-Quick-Befehl aktiviert System-FreeType; die Dockerdatei deklariert Entwicklungs- und Laufzeitpaket ausdrücklich. [BUILDING.md](docs/BUILDING.md) erklärt Ursache und Wiederholung.

Nachweis: 9/9 Qt-Setup-Prüfungen bestehen. Der neue Regressionstest schlägt gegen den bisherigen Builder für Linux fehl und besteht mit der Korrektur. Ein vollständiger Befehlsvergleich bestätigt, dass Core und Windows unverändert bleiben und bei Linux Quick ausschließlich der FreeType-Provider wechselt. Die GUI-/WSLg-Compose-Konfiguration wird akzeptiert. Der vollständige korrigierte Debian-/Docker-Build wurde von der Agentensitzung nicht ausgeführt und benötigt einen erneuten Benutzerlauf. Die nachfolgenden nativen GUI-Ergebnisse stammen aus dem zuvor geprüften Stand b2391a8; diese Buildkorrektur ändert keinen C++-/QML-Anwendungscode.

## Aktueller Nachweis: QML-Oberfläche (4g / 0.9.0)

Stand 10.12.2026. Die bisherige Qt-/SEN-Basis ist durch den Benutzer für c803aef bestätigt. Dieser Schritt ergänzt die lesende Anwendung SE Studio mit dem vorhandenen Qt-Testbackend und lokalem Katalog. [QML_STUDIO.md](docs/QML_STUDIO.md) erklärt Bedienung, Grenzen, Startumgebung und Lebensdauer.

| Prüfung | Tatsächlich ausgeführtes Ergebnis |
|---|---|
| Nativer Qt-/GUI-Build | C++17 mit Clang 23.1.6/LLVM-MinGW unter Windows; echte Qt-6.11.2-Shared-Libraries aus geprüften QtBase-, ShaderTools- und Declarative-Quellen gebaut und installiert |
| Voller CTest-Lauf | 29/29 Suiten erfolgreich; bestehende Kern-, Plugin-, Kanal-, Modell-, Schema- und GDB-Pretty-Printer-Tests eingeschlossen |
| Qt-freier Kernbuild | 15/15 Suiten erfolgreich bei deaktivierter Qt-Suche |
| qml-normal | Echte QML-Bindungen für drei Objekte; Beobachtung und Planung getrennt; reine Planung, zwei Fenstergrößen, veralteter Endstand, Neustart und vorzeitiger Stop über QML-Schaltflächen |
| qml-close / qml-failure | Fensterschluss während des Betriebs mit finalem Modellabschluss; fehlendes Plugin mit sichtbarer Fehlermeldung und weiterhin vorhandener Planung |
| Darstellung | Sieben echte Fenster-Screenshots geprüft. Test prüft auch Schriftverfügbarkeit und deutsche Zeichen; Windows-Offscreen-Systemschriftpfad ausdrücklich gesetzt |
| Statische Prüfung | qmllint-Ziel ohne Warnungen; QML mit Qt-6.11.2-qmlformat formatiert; clang-tidy für alle drei neuen C++-Dateien und geändertes Bewegungs-Testplugin ohne Projektbefunde; .clang-format/.clang-tidy unverändert; .clangd erhält die echte Datenbank des gewählten Presets über build/ide |
| clangd / VS Code | Neuer fester Editorpfad mit echter GUI-Compile-Datenbank; main.cpp einschließlich seiner App-Header geprüft, 0 Fehler |
| SDK-Verbrauch | Frische 0.9-Kern-/Qt-Installationen und unabhängige Verbraucher gebaut/ausgeführt. Der Qt-Modellverbraucher benötigt weder Gui, Qml, Quick noch Backend-Runtime |
| Installierte Anwendung | sim-studio aus neuem Installationspräfix mit installiertem Plugin und Beispielkatalog über seine Standardpfade erfolgreich im Normalmodus ausgeführt |
| Build-Konfiguration | Acht Qt-Setup-Prüfungen einschließlich gepinnter Archive und Reihenfolge Base → ShaderTools → Declarative; GUI-/WSLg-Compose-Konfiguration akzeptiert |
| Dokumentation | 23 gemeinsame Markdown-Quellen, 28 geprüfte UML-Sichten, 77 PDF-Seiten. Alle gerendert; 23 geänderte Seiten visuell geprüft, 54 Seitenkörper identisch zu zuvor geprüften Seiten. Ursprüngliche Ablaufserklärung unverändert erhalten |

Die GUI-Läufe verwenden die Windows-Offscreen-Plattform und Software-Rendering. Debian 12/GCC 12, der neue Docker-Quick-Build, WSLg und MobaXterm wurden von dieser Agentensitzung nicht ausgeführt. Die bisherigen Benutzerbestätigungen werden nicht auf die neue Oberfläche übertragen. Produkt-FOM-Abbildung und beide fachlichen Steueraktionen bleiben offen. Für den Zieltest den Quick-Container neu bauen und gcc12-qml-debug beziehungsweise die kombinierte SEN-/Quick-Variante aus der Startanleitung verwenden. Die folgenden Abschnitte halten historische Nachweise fest.

## Historischer Nachweis: Qt-Präsentationsadapter (4f / 0.8.0)

Stand 10.12.2026. Der Benutzer bestätigt alle SEN-Tests bis einschließlich sen-session-integration für 1359bf7. Der neue Qt-Präsentationsadapter wird gegen eigene Workspace-Ansichten geprüft. [QT_PRESENTATION.md](docs/QT_PRESENTATION.md) erklärt Rollen, Feldbesucher, Thread-/Lebensdauerregeln und den zusätzlichen Modellabschluss.

| Prüfung | Ausgeführtes Ergebnis |
|---|---|
| Voller nativer Build | 26/26 CTest-Suiten erfolgreich mit echtem QtCore 6.11.2; bestehende Backend-/Motion-Tests und Pretty-Printer bleiben bestanden |
| Qt-freier Kernbuild | 15/15 CTest-Suiten erfolgreich, Qt-Suche deaktiviert |
| Qt-Modellvertrag | Werte aus fremdem Thread, Qt-Zeilensignale, Rollen, Revision/Lauf, fehlende Werte versus Null, exakte 64-Bit-Revision, finaler Drain über 70 Ansichten, Überlast sowie Senke nach Modellzerstörung erfolgreich |
| End-to-End-Probe | Regulär geladenes Testbackend plus echter JSON-Katalog über Fachkern/Workspace bis zum Qt-Modell: beobachtet 1.570 m stale, unabhängig geplant 1.200 m |
| Feldaddition | Nur im Schema ergänzte vertical_speed_mps erscheint im unveränderten Qt-Produktionsadapter als climb_rate_mps: beobachtet 3 m/s stale, geplant 7 m/s |
| SDK-Installation | Frische Kern-/Qt-Installationen 0.8.0; unabhängige find_package(SimBackend 0.8)-Verbraucher gebaut und ausgeführt. Qt-Verbraucher linkt ausschließlich sim::qt_presentation und damit weder Application noch Backend-Runtime |
| Codequalität | Alle C++-Dateien mit unveränderten Benutzer-Formatregeln geprüft; clang-tidy für neues Modell, Probe, geändertes Testbackend, beide neue Tests und geänderten SEN-Host sauber |
| SEN-API | Bestehende SEN-Modell-/Reader-/Fixtureziele, MOC und drei Pluginobjekte geprüft; beide SEN-freien Hosts gelinkt. Keine inkompatible MSVC-/MinGW-Verknüpfung oder SEN-Ausführung durch die Agentensitzung |
| Dokumentation | 22 Markdown-Quellen, 26 UML-Sichten, 73 PDF-Seiten; alle gerendert, Änderungen visuell geprüft und unveränderte Seitenkörper mit geprüften Vorseiten verglichen; ursprüngliche Ablaufserklärung unverändert enthalten |

Die Agentenprüfung verwendet Windows/LLVM-MinGW/Clang 23.1.6. Ein aktueller Debian-/Docker-Lauf für 0.8.0 wurde hier nicht ausgeführt. Die bisherigen SEN-Zielnachweise gelten für den bestätigten Stand 1359bf7; die vollständigen SEN-Proben bleiben Regressionstests. Im bestehenden SEN-Dev-Container bash scripts/build.sh gcc12-sen-debug ausführen. QtQuick, sichtbare QML-Oberfläche, Produkt-FOM-Abbildung und Steuerbefehle sind weiterhin nicht implementiert. Die nachfolgenden Abschnitte dokumentieren frühere Nachweise.

## Historischer Nachweis: reguläre Sessions und Bewegungsport (4e / 0.7.0)

Stand 10.12.2026. Die vom Benutzer bestätigte SEN-Mehrbusbasis 1b1aab6 ist als eigener Nachweis festgehalten. Der neue Schritt verbindet einen eigenen typisierten Bewegungsport mit dem vorhandenen Factory-/Session-Lebenszyklus. [MOTION_RUNTIME.md](docs/MOTION_RUNTIME.md) erklärt Portbindung, Zustellkontext und Abschlussreihenfolge.

| Prüfung | Tatsächlich ausgeführtes Ergebnis |
|---|---|
| Nativer Qt-Build | 23/23 CTest-Suiten erfolgreich, einschließlich tatsächlichem Qt-Plugin-Laden, Backend-Regressionsprüfungen und Qt-Pretty-Printern |
| Qt-freier Kernbuild | 15/15 CTest-Suiten erfolgreich; Qt-Suche ausdrücklich deaktiviert |
| Neue Session-Probe | motion-session-contract prüft normales Ende, Rückstau über 64 Nachrichten, fehlendes Quellenende, frühen Stop, partiellen Startfehler, Überlast, fehlende Fähigkeit und Zerstörung im letzten Callback |
| Fachliche Rollen | 70 Beobachtungen vor finished; zuletzt 1.570 m als veraltet erhalten, Planung unabhängig bei 1.200 m |
| SDK-Installation | Frische Installationen 0.7.0; unabhängige find_package(SimBackend 0.7)-Verbraucher für Kern und volle Qt-Runtime gebaut/ausgeführt. Der zweite lädt das installierte Testplugin und erhält alle 70 Werte vor finished |
| Codequalität | Alle C++-Dateien mit originaler clang-format-Konfiguration geprüft. clang-tidy mit Benutzerregeln für vier geänderte normale TUs und zwei neue SEN-TUs sauber; Konfigurationsdateien unverändert |
| SEN-API | Offizielle SEN-Fixture-/Reader-/Modellbibliotheken sowie neue Plugin-MOC-/Objektdatei gebaut; neuer SEN-freier Qt-Host vollständig gelinkt. Keine inkompatible MSVC-/MinGW-Verknüpfung und kein SEN-Lauf behauptet |
| Architektur und Dokumentation | Bibliotheksgrenzen geprüft; 21 Markdown-Quellen und 24 UML-Sichten exportiert; alle 70 PDF-Seiten gerendert, Text und Darstellung geprüft. Die ursprüngliche Ablaufserklärung bleibt wörtlich erhalten |

Ausgeführt wurde mit Windows/LLVM-MinGW/Clang 23.1.6 und echtem QtCore 6.11.2. Die bestehende SEN-Basis bis 4d ist durch Benutzerläufe bestätigt. Der zusätzliche sen-session-integration-Test aus 4e benötigt einen neuen Lauf im bestehenden SEN-Dev-Container:

~~~bash
bash scripts/build.sh gcc12-sen-debug
~~~

Die SEN-SDK muss dafür nicht neu gebaut werden. Die Agentensitzung hat weder diesen neuen SEN-Lauf noch einen Debian-/Docker-Build ausgeführt. Produkt-FOM-Abbildung, dauerhafte SE-Verbindung, kooperativer Live-Stop, Schreiboperationen und GUI gehören nicht zum Nachweis dieses Schritts. Die nachfolgenden Abschnitte halten die historischen Entwicklungs- und Prüfnachweise fest.

## Historische Basis und Fortschreibungen

Stand: 08.12.2026. Basis ist der vom Benutzer gepushte Pretty-Printer-Fix 07860384bbaa3b19cbd41faebbb30ea3f9b547da. 0.6.0 ergänzt getrennte Fachverträge für Beobachtung und Planung, den lokalen JSON-Katalog und erzeugte typisierte Feldabbildung. Store, Projektionsmotor und technischer Qt-Backend-Vertrag bleiben erhalten. Die C-ABI-/C11-Tests aus 0.1 wurden mit dem entfernten Mechanismus abgelöst; die 54 Qt-Vertragsprüfungen bleiben erhalten.

Fortschreibung 09.12.2026: Die optionale SEN-SDK-Bereitstellung und die typisierte Kanalmechanik ergänzen zwei Testsuiten (nativ nun 21/21). Die Referenzprobe verwendet ein ladbares Qt-Testplugin mit eingebettetem SEN-TestKernel. Das Testmodell wurde mit dem offiziellen SEN-0.7.1-Codegenerator erzeugt; CMake übersetzt Adapter und generierte Quellen zu einer statischen Bibliothek, verarbeitet das Plugin mit MOC und übersetzt dessen Objektdatei. Der SEN-freie Qt-Host ist vollständig gelinkt. Der echte Debian-/SEN-Pluginlink und Laufzeitnachweis sind noch offen. Details stehen in [SEN_INTEGRATION.md](docs/SEN_INTEGRATION.md). Die nachfolgende Tabelle dokumentiert den vollständig geprüften Fachstand 0.6.0 vom 08.12.2026.

Buildkorrektur 10.12.2026: Der Benutzer meldete einen libtool-Konfigurationsfehler im SEN-Container. GNU make fehlte in der Paketliste. Die Dockerdatei und die frühe Werkzeugprüfung sind korrigiert; sechs SEN-Setup-Prüfungen und die Compose-Konfigurationsprüfung bestehen. Ein erfolgreicher vollständiger SEN-Containerbuild bleibt offen; Details stehen in [SEN_INTEGRATION.md](docs/SEN_INTEGRATION.md).

Laufzeitkorrektur 10.12.2026: Der anschließende Benutzerlauf erreicht sen-motion-integration und lädt das echte Plugin, scheitert aber an der Lebenszyklusprüfung. Der Subscription-Destruktor von SEN 0.7.1 meldet beim Abbau verbleibende Objekte als entfernt. Der Adapter trennt daher vor dem Reset ausdrücklich mit release(false), damit der anschließende Quellenverlust den letzten Lesestand als veraltet erhält. Der Test behält alle fachlichen Erwartungen bei und meldet jede Abweichung einzeln. Der echte Zieltest muss nach der Korrektur erneut laufen; Details und Wiederholungsbefehle stehen in [SEN_INTEGRATION.md](docs/SEN_INTEGRATION.md).

Nachweise für diese Korrektur: Adapter mit echten SEN-0.7.1-Headern übersetzt, Qt-Host gelinkt; Formatierung und clang-tidy der beiden geänderten C++-Dateien bestehen. Eine isolierte Qt-Hostprobe mit zwei temporären Testplugins akzeptiert die passende Quellenverlustfolge und weist eine zusätzliche Shutdown-Entfernung mit dem erwarteten Zählerfehler ab. Die vier vorhandenen Suiten motion-contract, motion-probe, workspace-contract und motion-channel bestehen. Diese Hostprobe verwendet eigene Wertnachrichten und ersetzt keinen SEN-Laufzeitnachweis.

Benutzerbestätigung 10.12.2026: Nach der Shutdown-Korrektur caa1f94 funktioniert sen-motion-integration im Zielcontainer. Das bestätigt den endlichen eingebetteten SEN-Test mit lokalem Bus, echtem Qt-Plugin sowie Discovery, Änderung, Entfernung, Quellenverlust und getrennter Planung. Der Agent hat diesen Zieltest nicht selbst ausgeführt. Eine Verbindung zur fremdverantworteten SE, Netzwerktransport, mehrere Busse, Produkt-FOMs und Steueroperationen sind damit nicht nachgewiesen. Produkt-/FOM-Bindings liegen laut Benutzer weiterhin nicht vor.

Teilschritt 4c vom 10.12.2026 trennt die lesende SEN-Komponente, die erzeugende Testsimulation und das generierte Testprotokoll in getrennte Bibliotheken. Reader und Producer verwenden eigene Busteilnehmer; SEN-Gruppe 3 wird vor Gruppe 2 abgebaut. Die bestehenden fachlichen Erwartungen und die release(false)-Korrektur bleiben erhalten. Die drei Bibliotheken sind mit echten SEN-0.7.1-Bindings übersetzt; Qt-MOC, Pluginobjekt und SEN-freier Qt-Host sind geprüft. Formatierung und clang-tidy der geänderten C++-Dateien bestehen. Alle 21 nativen CTest-Suiten einschließlich Architektur und Pretty-Printern bestehen erneut. Die isolierte Qt-Hostprobe akzeptiert die gültige Ereignisfolge und weist eine zusätzliche Shutdown-Entfernung ab.

Der erfolgreiche Benutzerlauf bestätigt den Basistest aus 4b, nicht die neu geänderte 4c-Aufteilung. Deren echter SEN-Ziellauf bleibt offen. Der Agent verbindet weiterhin keine inkompatiblen MSVC-/MinGW-Bibliotheken zu einem Laufzeitnachweis. [SEN_INTEGRATION.md](docs/SEN_INTEGRATION.md) erklärt die Bibliotheken, Konfiguration, Reihenfolge und den erneuten Testaufruf. UML und Gesamtdokumentation zeigen die neue Aufteilung.

Weitere Benutzerbestätigung 10.12.2026: Alle Tests der Aufteilung aus 4c (87387f7) funktionieren im Zielcontainer. Damit ist auch der Ablauf zwischen getrenntem ScenarioProducer und MotionReader über einen lokalen SEN-Bus bestätigt. Der Agent hat diesen Zieltest nicht selbst ausgeführt. Mehrbusbetrieb, echte SE-/Produkt-FOM-Abbildung und Steueroperationen waren nicht Gegenstand dieses Tests.

Teilschritt 4d vom 10.12.2026 ergänzt zwei lokale Busse mit getrennten Quellenkennungen, Epoch-/Sequenzkontexten und Readern. Ein atomares Stoppsignal beendet nur den ersten Reader; er löst im SEN-Kontext seine Subscription und meldet einmal Quellenverlust. Der zweite Bus liefert weiter. Der vorhandene Einbustest bleibt erhalten; ein zusätzliches Qt-Testplugin verwendet denselben endlichen Testport. Die neue sen-multibus-integration ist im Zielcontainer noch auszuführen.

Für 4d bestehen alle 22 nativen CTest-Suiten einschließlich sen-probe-contract, Architekturprüfung und Qt-Pretty-Printern. Der neue Vertragstest prüft gleiche opake Objektkennungen und Sequenzen aus verschiedenen Quellen, getrennte Zwischenzustände, weitere Lieferung nach dem ersten Quellenverlust, unveränderte Planung, späte Nachrichten und absichtliche Wertevermischung. Drei temporäre Qt-Hostproben prüfen gültige Einbus-/Mehrbusfolgen und eine zusätzliche fehlerhafte Entfernung. Diese Proben transportieren eigene Werte und führen SEN nicht aus. Modell-/Reader-/Fixture-Bibliotheken, beide Pluginobjekte/MOC und der SEN-freie Host sind gegen die echte SDK übersetzt. Formatierung und clang-tidy der geänderten C++-Dateien bestehen. [SEN_MULTIBUS.md](docs/SEN_MULTIBUS.md) und UML-Sicht 23 erklären Ablauf, Besitz und die noch offenen Nachweise.

Benutzerbestätigung 10.12.2026: Alle Tests von 4d (1b1aab6) funktionieren im Zielcontainer. Damit sind Einbus- und Mehrbusprobe einschließlich der unabhängig beendeten Datenversorgung bestätigt. Dies ist ein Benutzerbericht, keine eigene Zielausführung des Agenten. Netzwerktransport, reale SE-/FOM-Abbildung und Steueroperationen bleiben außerhalb dieses Nachweises.

## Fachliche Umsetzung vom 08.12.2026

Die beauftragten Schritte 1–3 sind umgesetzt. Schritt 1 definiert eigene Identität mit Laufkontext, Planung und Ansicht; Schritt 2 verbindet eine Live-Testquelle mit dem echten lokalen JSON-Katalog; Schritt 3 trennt wiederverwendbare Fachwerte vom Quellenumschlag und erzeugt die typisierte Feldabbildung. Details stehen in [IMPLEMENTATION_STEPS.md](docs/IMPLEMENTATION_STEPS.md).

B-01/B-02 sind ausgeführte Abnahmen: Beobachtet 1.500 m und geplant 1.200 m bleiben getrennt; nach Live-Ausfall bleibt der beobachtete Wert veraltet und wird nicht durch Planung ersetzt. Die übrigen 20 B-/E-/M-Szenarien bleiben Entwurf. Schritt 4/5, echte SEN-Anbindung und Steuerung wurden auf Benutzerwunsch zurückgestellt. Für spätere Steuerung sind Kurs/Geschwindigkeit über Grund und Höhe MSL vereinbart. Dokumentationsnachweise stehen in [PRUEFUNG.json](docs/architecture/PRUEFUNG.json).

## Tatsächlich ausgeführt

| Prüfung | Umgebung / Ergebnis |
|---|---|
| Qt 6.11.2 | Historischer SDK-Nachweis aus 0.2.1: scripts/build_qt.py nativ mit vorhandenem Quell-/Archivcache ausgeführt; Shared-SDK gebaut/installiert, fest gepinnte offizielle SHA-256 geprüft |
| C++17-Build | Windows, LLVM-MinGW/Clang 23.1.6, CMake 3.31.10, Ninja, Qt 6.11.2; erfolgreich |
| Bewegungsdatenkern | 79 Vertragsprüfungen: feldweise Aggregation, Herkunft, Verfügbarkeit, Entfernung, Epoch/Generation, Reihenfolge, ungültige Werte, mehrere Entitäten und Thread-/Reentranzregeln; erfolgreich |
| Schema-Erweiterung | Zusätzliche Vertikalgeschwindigkeit und anders benanntes Ansichtsfeld aus einer Schemakopie erzeugt, separat kompiliert und auf Transport/Grenzen geprüft; keine Änderung an Store/Projektionsmotor |
| Gemischte Typen | Zweite Familie mit bool, Enum, double, begrenztem Text und int64; eigene Ansicht mit umbenannten und weggelassenen Feldern; Herkunft unveränderlich geteilt |
| Feldskalierung | Drei tatsächlich getrennt erzeugte/kompilierte Modelle mit 10, 100 und 1.000 gemischten Feldern; 1.000 Entitäten / 2.000 Bindungen; alle Felder der Zielbeiträge befüllt. 100 Updates ergeben jeweils 100 Projektionen und 200 betrachtete Bindungen |
| Generator | Vier Python-Vertragstests einschließlich ungültiger Schemas, Int64-Grenzen, deterministischer Ausgabe, Duplikaterkennung und unveränderter eigener Fachdateien |
| Qt-freier Paketverbraucher | Frische Kerninstallation 0.6.0; unabhängiges find_package(SimBackend 0.6)-Projekt mit deaktivierter Qt-Suche gebaut und ausgeführt; erfolgreich |
| Planungsrollen und Workspace | Eigene Identität/Lauf, getrennte Beobachtung/Planung, Quellenentfernung, eigene Snapshots, Revision-/Ursprungsregeln, ungültige Werte, Reentranz und Aufruferthread; erfolgreich |
| Echter Katalogimport | JSON-Datei gelesen; Schema, Typen, Revisionen, Grenzen, unbekannte Felder, doppelte Kennungen und Größenlimit geprüft; erfolgreich |
| Rollenübergreifende Feldaddition | Nur eine Schemakopie um vertical_speed_mps/climb_rate_mps erweitert: derselbe Parser liest Plan 7 m/s, dieselbe Anwendung zeigt Beobachtung 3 m/s; gemeinsame Bereichsregel lehnt Plan 101 m/s ab. Keine feldspezifische Änderung an Parser, Workspace, Store oder Projektionsmotor |
| Fachliche Konsolenprobe | Echtdatei importiert, Beobachtung und Planung angezeigt, Quellenverlust als veraltet ausgewiesen; B-01/B-02 erfolgreich |
| Backend-Vertrag | 54 Prüfungen mit echten ladbaren Qt-Plugins und Datenquellen-Threads; erfolgreich |
| Fehlerfälle | Fehlende Datei, falsche IID/Vertragsversion, fehlendes Factory-Interface, Start-/Factoryfehler, falsche Quellen-ID, beide Überlastwege, falscher Aufruferthread; erfolgreich |
| Lebensdauer | Mehrere Sessions, wiederholtes Stoppen, keine Zustellung nach finished, Zerstörung einer aktiven Session-Steuerung; erfolgreich |
| Konsolenprobe | Ohne Poll-Schleife: Statusmeldungen, drei automatische Heartbeats, final Stopped; erfolgreich |
| Architektur | Eigene Header Qt-/SEN-frei, Qt-Registrierung getrennt, kein statisches Linken gegen das Backend; erfolgreich |
| CTest | 19 Testsuiten mit nativer Compiler-/GDB-Überschreibung und SDK Qt 6.11.2, alle erfolgreich; Conan wurde dafür nicht aufgerufen |
| Qt-Pretty-Printer | Gepinnte KDevelop-Revision b3759e542cd7b53ac5d30d1b314231c06ee2a06a, zehn Dateien einschließlich Lizenzen per SHA-256 geprüft und installiert |
| Echter GDB-Test | GDB 18.1/MSYS2 mit Python 3.14.10 unter Windows; QString, QByteArray, QStringList und QList<int> aus einem angehaltenen Qt-6.11.2-Prozess geprüft; erfolgreich |
| GDB/MI | Eigener echter GDB/MI-Lauf liefert QString-Darstellung und die drei QList-Kinder; erfolgreich |
| Debugger-Setup | Fünf Prüfungen für Manifest, Pfade, fehlerhaften Download, zweimaliges Laden und Start-/Attach-Konfiguration; erfolgreich |
| Qt-Setup | Sechs Python-Prüfungen: beschädigter Cache/Download, Archivgrenzen und getrennte SDK-/Conan-Presets; erfolgreich |
| ASan und UBSan | Neuer Qt-freier Kernbuild 0.6.0 mit AddressSanitizer und UndefinedBehaviorSanitizer: 13 Testsuiten einschließlich Workspace und gemischter 10-/100-/1.000-Felder-Fixtures erfolgreich, keine gemeldeten Befunde. JSON-Parser und QtCore wurden nicht mit Sanitizern geprüft; der technische Qt-Backend-Nachweis aus 0.2 bleibt historisch |
| CMake-Installation/Verbraucher | 0.6.0: frischer Kernpräfix sowie voller SDK-Präfix installiert. Je ein unabhängiger Verbraucher gebaut/ausgeführt; der zweite nutzt Anwendung und Katalog ausschließlich über eigene öffentliche Header. Installierte Szenarioprobe erfolgreich. Qt-Host-/Plugin-Paketverbraucher aus 0.3.0 bleibt historischer Nachweis |
| Formatstil | Bereitgestellte .clang-format unverändert; Formatprüfung mit LLVM 23.1.6 erfolgreich |
| clang-tidy | Alle neun Produktionsdateien mit Projektkonfiguration analysiert; keine sichtbaren Projektbefunde. Qt-/Systemheader-Diagnosen bleiben gefiltert |
| clangd | Alle neun Produktionsdateien mit echter Compile-Datenbank geprüft; 0 Fehler |
| Dokumentation | 21 PlantUML-Sichten geprüft/gerendert; gemeinsame Exporte aus 18 Markdown-Quellen; lokale Links, Quelldigests und unveränderte Ablauf-Erklärung geprüft |
| PDF-Sichtprüfung | Alle Seiten gerendert und visuell geprüft. Seitenzahl und genauer Nachweis stehen in PRUEFUNG.json |
| Compose-Konfiguration | docker compose config --quiet akzeptiert compose.yaml |

Zusätzlich wurden die neuen Feld- und Feldadditions-Vertragstests mit derselben clang-tidy-Konfiguration geprüft. Der absichtlich ungültige Enumwert ist lokal und begründet als Negativtest ausgenommen. Ein zusätzlicher Analyseversuch der sehr großen Skalierungs-Testdatei wurde nach 120 Sekunden beendet; für diese Datei liegt kein vollständiger clang-tidy-Nachweis vor. Ihre Compiler-, Laufzeit- und Sanitizerprüfungen bestehen.

Die Speicherprüfung ergänzt die Lebensdauertests, ist aber kein allgemeiner Beweis der Race-Freiheit. ThreadSanitizer wurde nicht ausgeführt. Lokale maschinenbezogene Buildprotokolle und heruntergeladene Toolchains werden nicht versioniert.

## Historischer Release-Vergleich aus 0.5.0

Drei native Release-Läufe aus Version 0.5.0 auf diesem Windows-Entwicklungsrechner, LLVM-MinGW/Clang 23.1.6, C++17. Median der mittleren Dauer je Update: 1.44 Mikrosekunden bei 10 Feldern, 6.65 bei 100 Feldern und 162.11 bei 1.000 Feldern. Je Lauf 100 Updates, 1.000 registrierte Entitäten und 2.000 Bindungen; alle Felder der Zielbeiträge befüllt. Jeder Lauf bestätigt 100 Projektionen und 200 betrachtete Bindungen. Rohwerte stehen in [validation.json](validation.json). Diese Zeiten wurden für 0.6.0 nicht neu erhoben; dessen Skalierungsfixtures prüfen Funktion und Indexzählungen.

Die Zeit umfasst Befüllen, Kopieren, Validieren, Speichern, Projizieren, Vergleichen und die synchrone Testsenke. Aufbau und Quellenfallback sind nicht zeitgemessen. Nur eine Entität wird aktiv geändert. Die Ergebnisse sind lokale Vergleichswerte ohne Latenzgarantie und kein Debian-/SEN-/GUI-Lastnachweis; Ablauf und Grenzen beschreibt [SCALING.md](docs/SCALING.md).

## Noch nicht nachgewiesen

Der direkte WSL-Aufruf dieser Agentensitzung wird weiterhin mit Wsl/E_ACCESSDENIED und der Docker-Engine-Zugriff mit permission denied abgewiesen. Das ist keine Diagnose einer defekten Benutzerinstallation.

Daher sind Debian-12/GCC-12-Ausführung, Linux-Plugin-Laden und der mehrstufige Container-Neubau hier nicht ausgeführt. Der Standard-Container baut QtCore 6.11.2 nun selbst; ein Conan-Remote ist dafür nicht nötig. Geprüft wurde der Quellbuildhelfer auf Windows mit LLVM-MinGW sowie das SDK-Preset mit Compilerüberschreibung für diese Prüfumgebung. Das ist kein Debian-/Docker-Test. Die systemweite Debian-GDB-Initialisierung und ein tatsächlicher Linux-/VS-Code-Attach wurden hier nicht ausgeführt. Der Image-Build enthält dafür eine automatische Registrierungsprüfung; der echte GDB-Wertetest wird bei vorhandenem GDB/Printer-Pfad als CTest angelegt.

Zum Zieltest in der normalen Ubuntu-24.04-WSL-Sitzung im aktuellen Git-Klon:

~~~bash
bash scripts/container-check.sh
~~~

Nur der ausdrücklich gewählte Conan-Buildweg benötigt ein passendes Remote. Der öffentliche ConanCenter-Endpunkt für qt/6.11.2 lieferte beim Check HTTP 404; qt/6.11.3 lieferte HTTP 200. Der Standardbuild verwendet weiterhin exakt Qt 6.11.2.

## Historischer Umfang vor der QML-Oberfläche

Implementiert sind technischer Qt-Backend-Unterbau, Qt-/SEN-freier Fachkern, getrennte Beobachtung/Planung und JSON-Katalogadapter. Die Motion-Runtime verbindet eigene Bewegungswerte mit regulären Sessions; SEN-Testmodellproben bis 4d sind vom Benutzer bestätigt. Produkt-FOMs, dauerhafte SE-Anbindung, Produkt-Discovery, Schreibaufträge und GUI bleiben nachfolgende Schritte.

## Benutzerbestätigung 10.12.2026: SEN-Session-Anbindung 4e

Der Benutzer bestätigt alle Tests einschließlich sen-session-integration für den Stand 1359bf7. Der Nachweis umfasst die reguläre Factory-/Session-Grenze, den typisierten Bewegungsport und die endliche lokale SEN-Mehrbus-Fixture mit eigenem Testmodell. Die Agentensitzung hat den SEN-Ziellauf nicht selbst ausgeführt. Eine Verbindung zur fremdverantworteten Produkt-SE, Netzwerktransport und Schreiboperationen werden daraus nicht abgeleitet.

## Benutzerbestätigung 10.12.2026: Qt-Präsentationsadapter 4f

Der Benutzer bestätigt alle Tests für c803aef. Der Nachweis umfasst den lesenden Qt-Präsentationsadapter, die Schema-Feldaddition und die bisherigen Backend-/SEN-Regressionstests. Eine sichtbare QML-Oberfläche ist erst der nächste Schritt; die Agentensitzung hat den Benutzer-Ziellauf nicht selbst ausgeführt.
