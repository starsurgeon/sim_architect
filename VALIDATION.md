# Validierung von Backend und Datenkern 0.5.0

Stand: 07.12.2026. Basis ist der vom Benutzer gepushte Pretty-Printer-Fix 07860384bbaa3b19cbd41faebbb30ea3f9b547da. 0.5.0 vereinfacht den vorhandenen Datenkern durch eigene Feldschemas, erzeugte Standardmechanik, einen gemeinsamen Store/Projektionsmotor und gezielte Updates. Der technische Qt-Backend-Vertrag bleibt unverändert. Die C-ABI-/C11-Tests aus 0.1 wurden mit dem entfernten Mechanismus abgelöst; die 54 Qt-Vertragsprüfungen bleiben erhalten.

## Fachlicher Dokumentationsschritt vom 08.12.2026

Der Implementierungsstand bleibt 0.5.0. Fachmodell, drei Anwendungsfälle einschließlich getrennter Zielvorgabe/direkter Zustandssetzung und ADR 0006 wurden als Arbeitsentwurf ergänzt. Die dazugehörigen B-/E-/M-Szenarien sind künftige Abnahmen und keine bereits ausgeführten Tests. Neue Fachports und Anwendungsfälle wurden in diesem Schritt nicht implementiert. Die nachfolgenden nativen Laufzeitnachweise stammen aus dem Implementierungsschritt vom 07.12.2026. Aktuelle Dokumentationsnachweise stehen in [PRUEFUNG.json](docs/architecture/PRUEFUNG.json).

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
| Qt-freier Paketverbraucher | Reine Kerninstallation; unabhängiges find_package(SimBackend 0.5)-Projekt mit deaktivierter Qt-Suche gebaut und ausgeführt; erfolgreich |
| Backend-Vertrag | 54 Prüfungen mit echten ladbaren Qt-Plugins und Datenquellen-Threads; erfolgreich |
| Fehlerfälle | Fehlende Datei, falsche IID/Vertragsversion, fehlendes Factory-Interface, Start-/Factoryfehler, falsche Quellen-ID, beide Überlastwege, falscher Aufruferthread; erfolgreich |
| Lebensdauer | Mehrere Sessions, wiederholtes Stoppen, keine Zustellung nach finished, Zerstörung einer aktiven Session-Steuerung; erfolgreich |
| Konsolenprobe | Ohne Poll-Schleife: Statusmeldungen, drei automatische Heartbeats, final Stopped; erfolgreich |
| Architektur | Eigene Header Qt-/SEN-frei, Qt-Registrierung getrennt, kein statisches Linken gegen das Backend; erfolgreich |
| CTest | 14 Testsuiten über das SDK-Preset mit nativer Compiler-/GDB-Überschreibung, alle erfolgreich; Conan wurde dafür nicht aufgerufen |
| Qt-Pretty-Printer | Gepinnte KDevelop-Revision b3759e542cd7b53ac5d30d1b314231c06ee2a06a, zehn Dateien einschließlich Lizenzen per SHA-256 geprüft und installiert |
| Echter GDB-Test | GDB 18.1/MSYS2 mit Python 3.14.10 unter Windows; QString, QByteArray, QStringList und QList<int> aus einem angehaltenen Qt-6.11.2-Prozess geprüft; erfolgreich |
| GDB/MI | Eigener echter GDB/MI-Lauf liefert QString-Darstellung und die drei QList-Kinder; erfolgreich |
| Debugger-Setup | Fünf Prüfungen für Manifest, Pfade, fehlerhaften Download, zweimaliges Laden und Start-/Attach-Konfiguration; erfolgreich |
| Qt-Setup | Sechs Python-Prüfungen: beschädigter Cache/Download, Archivgrenzen und getrennte SDK-/Conan-Presets; erfolgreich |
| ASan und UBSan | Neuer Qt-freier Kernbuild 0.5.0 mit AddressSanitizer und UndefinedBehaviorSanitizer: 11 Testsuiten einschließlich 79 fachlicher Prüfungen und gemischter 10-/100-/1.000-Felder-Fixtures erfolgreich, keine gemeldeten Befunde. Der technische Qt-Backend-Nachweis aus 0.2 bleibt historisch; QtCore selbst normal gebaut |
| CMake-Installation/Verbraucher | 0.5.0: neuer reiner Kernpräfix und unabhängiger Verbraucher erfolgreich. Qt-Host-/Plugin-Paketverbraucher aus 0.3.0 bleibt historischer Nachweis; der aktuelle Qt-Lebenszyklus ist erneut durch die Backend-Vertragstests geprüft |
| Formatstil | Bereitgestellte .clang-format unverändert; Formatprüfung mit LLVM 23.1.6 erfolgreich |
| clang-tidy | Alle sechs Produktionsdateien mit Projektkonfiguration analysiert; keine sichtbaren Projektbefunde. Qt-/Systemheader-Diagnosen bleiben gefiltert |
| clangd | Alle sechs Produktionsdateien mit echter Compile-Datenbank geprüft; 0 Fehler |
| Dokumentation | Nachweis des Implementierungsschritts 07.12.2026: 17 PlantUML-Sichten und gemeinsame Exporte. Der aktualisierte Fachentwurf vom 08.12.2026 wird separat in PRUEFUNG.json nachgewiesen. |
| PDF-Sichtprüfung | Historischer Export 07.12.2026: 46 Seiten geprüft. Aktuelle Seitenzahl und Sichtprüfung des Exports vom 08.12.2026 stehen in PRUEFUNG.json. |
| Compose-Konfiguration | docker compose config --quiet akzeptiert compose.yaml |

Zusätzlich wurden die neuen Feld- und Feldadditions-Vertragstests mit derselben clang-tidy-Konfiguration geprüft. Der absichtlich ungültige Enumwert ist lokal und begründet als Negativtest ausgenommen. Ein zusätzlicher Analyseversuch der sehr großen Skalierungs-Testdatei wurde nach 120 Sekunden beendet; für diese Datei liegt kein vollständiger clang-tidy-Nachweis vor. Ihre Compiler-, Laufzeit- und Sanitizerprüfungen bestehen.

Die Speicherprüfung ergänzt die Lebensdauertests, ist aber kein allgemeiner Beweis der Race-Freiheit. ThreadSanitizer wurde nicht ausgeführt. Lokale maschinenbezogene Buildprotokolle und heruntergeladene Toolchains werden nicht versioniert.

## Kontrollierter Release-Vergleich

Drei native Release-Läufe auf diesem Windows-Entwicklungsrechner, LLVM-MinGW/Clang 23.1.6, C++17. Median der mittleren Dauer je Update: 1.44 Mikrosekunden bei 10 Feldern, 6.65 bei 100 Feldern und 162.11 bei 1.000 Feldern. Je Lauf 100 Updates, 1.000 registrierte Entitäten und 2.000 Bindungen; alle Felder der Zielbeiträge befüllt. Jeder Lauf bestätigt 100 Projektionen und 200 betrachtete Bindungen. Rohwerte stehen in [validation.json](validation.json).

Die Zeit umfasst Befüllen, Kopieren, Validieren, Speichern, Projizieren, Vergleichen und die synchrone Testsenke. Aufbau und Quellenfallback sind nicht zeitgemessen. Nur eine Entität wird aktiv geändert. Die Ergebnisse sind lokale Vergleichswerte ohne Latenzgarantie und kein Debian-/SEN-/GUI-Lastnachweis; Ablauf und Grenzen beschreibt [SCALING.md](docs/SCALING.md).

## Noch nicht nachgewiesen

Der direkte WSL-Aufruf dieser Agentensitzung wird weiterhin mit Wsl/E_ACCESSDENIED und der Docker-Engine-Zugriff mit permission denied abgewiesen. Das ist keine Diagnose einer defekten Benutzerinstallation.

Daher sind Debian-12/GCC-12-Ausführung, Linux-Plugin-Laden und der mehrstufige Container-Neubau hier nicht ausgeführt. Der Standard-Container baut QtCore 6.11.2 nun selbst; ein Conan-Remote ist dafür nicht nötig. Geprüft wurde der Quellbuildhelfer auf Windows mit LLVM-MinGW sowie das SDK-Preset mit Compilerüberschreibung für diese Prüfumgebung. Das ist kein Debian-/Docker-Test. Die systemweite Debian-GDB-Initialisierung und ein tatsächlicher Linux-/VS-Code-Attach wurden hier nicht ausgeführt. Der Image-Build enthält dafür eine automatische Registrierungsprüfung; der echte GDB-Wertetest wird bei vorhandenem GDB/Printer-Pfad als CTest angelegt.

Zum Zieltest in der normalen Ubuntu-24.04-WSL-Sitzung im aktuellen Git-Klon:

~~~bash
bash scripts/container-check.sh
~~~

Nur der ausdrücklich gewählte Conan-Buildweg benötigt ein passendes Remote. Der öffentliche ConanCenter-Endpunkt für qt/6.11.2 lieferte beim Check HTTP 404; qt/6.11.3 lieferte HTTP 200. Der Standardbuild verwendet weiterhin exakt Qt 6.11.2.

## Umfang

Implementiert sind technischer Qt-Backend-Unterbau und ein davon separat prüfbarer Qt-/SEN-freier Datenkern mit Quellenbeiträgen, erzeugten Motion-/VehicleSystems-Verträgen und feldweiser Projektion. Fachlicher Runtime-Transport, SEN 0.7.1, Produkt-FOMs, automatische Objektdiscovery, Szenariokatalog, Schreibaufträge und GUI bleiben nachfolgende Integrationsschritte.
