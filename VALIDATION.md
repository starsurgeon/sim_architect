# Validierung von Backend 0.3.0

Stand: 06.12.2026. Basis ist fc762ef einschließlich der Benutzer-Cleanups und Qt-GDB-Printer. 0.3.0 benennt die öffentliche Session-Steuerung und die internen Ereigniskanäle um und aktualisiert die gesamte Projekt-Dokumentation. Laufzeitverhalten und Plugin-Interfaces bleiben erhalten; die Host-API benötigt eine Quellcodeanpassung. Die C-ABI-/C11-Tests aus 0.1 wurden mit dem entfernten Mechanismus abgelöst; die 54 Qt-Vertragsprüfungen bleiben erhalten.

## Tatsächlich ausgeführt

| Prüfung | Umgebung / Ergebnis |
|---|---|
| Qt 6.11.2 | Historischer SDK-Nachweis aus 0.2.1: scripts/build_qt.py nativ mit vorhandenem Quell-/Archivcache ausgeführt; Shared-SDK gebaut/installiert, fest gepinnte offizielle SHA-256 geprüft |
| C++17-Build | Windows, LLVM-MinGW/Clang 23.1.6, CMake 3.31.10, Ninja, Qt 6.11.2; erfolgreich |
| Backend-Vertrag | 54 Prüfungen mit echten ladbaren Qt-Plugins und Datenquellen-Threads; erfolgreich |
| Fehlerfälle | Fehlende Datei, falsche IID/Vertragsversion, fehlendes Factory-Interface, Start-/Factoryfehler, falsche Quellen-ID, beide Überlastwege, falscher Aufruferthread; erfolgreich |
| Lebensdauer | Mehrere Sessions, wiederholtes Stoppen, keine Zustellung nach finished, Zerstörung einer aktiven Session-Steuerung; erfolgreich |
| Konsolenprobe | Ohne Poll-Schleife: Statusmeldungen, drei automatische Heartbeats, final Stopped; erfolgreich |
| Architektur | Eigene Header Qt-/SEN-frei, Qt-Registrierung getrennt, kein statisches Linken gegen das Backend; erfolgreich |
| CTest | Sieben Testsuiten über das SDK-Preset mit nativer Compiler-/GDB-Überschreibung, alle erfolgreich; Conan wurde dafür nicht aufgerufen |
| Qt-Pretty-Printer | Gepinnte KDevelop-Revision b3759e542cd7b53ac5d30d1b314231c06ee2a06a, zehn Dateien einschließlich Lizenzen per SHA-256 geprüft und installiert |
| Echter GDB-Test | GDB 18.1/MSYS2 mit Python 3.14.10 unter Windows; QString, QByteArray, QStringList und QList<int> aus einem angehaltenen Qt-6.11.2-Prozess geprüft; erfolgreich |
| GDB/MI | Eigener echter GDB/MI-Lauf liefert QString-Darstellung und die drei QList-Kinder; erfolgreich |
| Debugger-Setup | Fünf Prüfungen für Manifest, Pfade, fehlerhaften Download, zweimaliges Laden und Start-/Attach-Konfiguration; erfolgreich |
| Qt-Setup | Sechs Python-Prüfungen: beschädigter Cache/Download, Archivgrenzen und getrennte SDK-/Conan-Presets; erfolgreich |
| ASan und UBSan | Historischer Nachweis aus 0.2 für das semantisch unveränderte Laufzeitverhalten; in 0.3.0 nicht erneut ausgeführt: drei Testsuiten erfolgreich, keine gemeldeten Befunde. QtCore selbst normal gebaut |
| CMake-Installation/Verbraucher | Erneut für 0.3.0: unabhängiges Projekt mit find_package(SimBackend 0.3), neuem Controller-Header und realem Session-/Plugin-Lebenszyklus erfolgreich; neuer Installationspräfix ohne alten Host-Header |
| Formatstil | Bereitgestellte .clang-format unverändert; Formatprüfung mit LLVM 23.1.6 erfolgreich |
| clang-tidy | Drei Produktionsdateien mit Projektkonfiguration nach der Umbenennung analysiert; keine sichtbaren Projektbefunde. Qt-/Systemheader-Diagnosen bleiben gefiltert |
| clangd | Alle drei Produktionsdateien nach der Umbenennung erneut mit echter Compile-Datenbank geprüft; 0 Fehler |
| Dokumentation | Lokale Links, aktuelle Benennung und Export-Prüfsummen geprüft; 15 PlantUML-Quellen mit 1.2025.10 geprüft und als SVG gerendert; gemeinsame HTML-/PDF-Ausgabe erzeugt |
| PDF-Sichtprüfung | Alle 36 Seiten mit Poppler gerendert und visuell geprüft; Ablauftext aus dem PDF extrahiert und wörtlich bestätigt |
| Compose-Konfiguration | docker compose config --quiet akzeptiert compose.yaml |

Die Speicherprüfung ergänzt die Lebensdauertests, ist aber kein allgemeiner Beweis der Race-Freiheit. ThreadSanitizer wurde nicht ausgeführt. Lokale maschinenbezogene Buildprotokolle und heruntergeladene Toolchains werden nicht versioniert.

## Noch nicht nachgewiesen

Der direkte WSL-Aufruf dieser Agentensitzung wird weiterhin mit Wsl/E_ACCESSDENIED und der Docker-Engine-Zugriff mit permission denied abgewiesen. Das ist keine Diagnose einer defekten Benutzerinstallation.

Daher sind Debian-12/GCC-12-Ausführung, Linux-Plugin-Laden und der mehrstufige Container-Neubau hier nicht ausgeführt. Der Standard-Container baut QtCore 6.11.2 nun selbst; ein Conan-Remote ist dafür nicht nötig. Geprüft wurde der Quellbuildhelfer auf Windows mit LLVM-MinGW sowie das SDK-Preset mit Compilerüberschreibung für diese Prüfumgebung. Das ist kein Debian-/Docker-Test. Die systemweite Debian-GDB-Initialisierung und ein tatsächlicher Linux-/VS-Code-Attach wurden hier nicht ausgeführt. Der Image-Build enthält dafür eine automatische Registrierungsprüfung; der echte GDB-Wertetest wird bei vorhandenem GDB/Printer-Pfad als CTest angelegt.

Zum Zieltest in der normalen Ubuntu-24.04-WSL-Sitzung im aktuellen Git-Klon:

~~~bash
bash scripts/container-check.sh
~~~

Nur der ausdrücklich gewählte Conan-Buildweg benötigt ein passendes Remote. Der öffentliche ConanCenter-Endpunkt für qt/6.11.2 lieferte beim Check HTTP 404; qt/6.11.3 lieferte HTTP 200. Der Standardbuild verwendet weiterhin exakt Qt 6.11.2.

## Umfang

Implementiert sind technische Quellenverträge, Qt-Plugin-Registrierung, Catalog/Session-Steuerung, begrenzte ereignisgesteuerte Zustellung und Testadapter. SEN 0.7.1, produktbezogene FOMs, automatische Objektdiscovery, Szenariokatalog, fachliche Aggregation und GUI bleiben nachfolgende Schritte.
