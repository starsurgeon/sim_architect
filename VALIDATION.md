# Validierung von Backend 0.2.1

Stand: 05.12.2026. Die Runtime bleibt gegenüber 0.2 unverändert. 0.2.1 korrigiert die Qt-Beschaffung und den Standardbuild. Die C-ABI-/C11-Tests aus 0.1 wurden mit dem entfernten Mechanismus abgelöst; die folgenden 54 Prüfungen sind die neuen Qt-Vertragstests.

## Tatsächlich ausgeführt

| Prüfung | Umgebung / Ergebnis |
|---|---|
| Qt 6.11.2 | scripts/build_qt.py nativ mit vorhandenem Quell-/Archivcache ausgeführt; Shared-SDK gebaut/installiert, fest gepinnte offizielle SHA-256 geprüft |
| C++17-Build | Windows, LLVM-MinGW/Clang 23.1.6, CMake 3.31.10, Ninja, Qt 6.11.2; erfolgreich |
| Backend-Vertrag | 54 Prüfungen mit echten ladbaren Qt-Plugins und Producer-Threads; erfolgreich |
| Fehlerfälle | Fehlende Datei, falsche IID/Vertragsversion, fehlendes Factory-Interface, Start-/Factoryfehler, falsche Quellen-ID, beide Überlastwege, falscher Aufruferthread; erfolgreich |
| Lebensdauer | Mehrere Sessions, wiederholtes Stoppen, keine Zustellung nach finished, Zerstörung einer aktiven Runtime; erfolgreich |
| Konsolenprobe | Ohne Poll-Schleife: Statusmeldungen, drei automatische Heartbeats, final Stopped; erfolgreich |
| Architektur | Eigene Header Qt-/SEN-frei, Qt-Registrierung getrennt, kein statisches Linken gegen das Backend; erfolgreich |
| CTest | Vier Testsuiten über das normale SDK-Preset, alle erfolgreich; Conan wurde dafür nicht aufgerufen |
| Qt-Setup | Sechs Python-Prüfungen: beschädigter Cache/Download, Archivgrenzen und getrennte SDK-/Conan-Presets; erfolgreich |
| ASan und UBSan | Nachweis aus 0.2 für den unveränderten C++-Code: drei Testsuiten erfolgreich, keine gemeldeten Befunde. QtCore selbst normal gebaut |
| CMake-Installation/Verbraucher | Nachweis aus 0.2 für die unveränderte API: eigenes Projekt mit find_package(SimBackend 0.2), sim::qt_runtime und installiertem Plugin erfolgreich |
| Formatstil | Bereitgestellte .clang-format unverändert; Formatprüfung mit LLVM 23.1.6 erfolgreich |
| clang-tidy | Produktionsdateien analysiert; keine als Fehler eingestuften Befunde. Nicht blockierende Hinweise bleiben sichtbar |
| clangd | Drei Produktionsdateien mit echter Qt-Compile-Datenbank geprüft; 0 Fehler |
| Compose-Konfiguration | docker compose config --quiet akzeptiert compose.yaml |

Die Speicherprüfung ergänzt die Lebensdauertests, ist aber kein allgemeiner Beweis der Race-Freiheit. ThreadSanitizer wurde nicht ausgeführt. Lokale maschinenbezogene Buildprotokolle und heruntergeladene Toolchains werden nicht versioniert.

## Noch nicht nachgewiesen

Der direkte WSL-Aufruf dieser Agentensitzung wird weiterhin mit Wsl/E_ACCESSDENIED und der Docker-Engine-Zugriff mit permission denied abgewiesen. Das ist keine Diagnose einer defekten Benutzerinstallation.

Daher sind Debian-12/GCC-12-Ausführung, Linux-Plugin-Laden und der mehrstufige Container-Neubau hier nicht ausgeführt. Der Standard-Container baut QtCore 6.11.2 nun selbst; ein Conan-Remote ist dafür nicht nötig. Geprüft wurde der Quellbuildhelfer auf Windows mit LLVM-MinGW sowie das SDK-Preset mit Compilerüberschreibung für diese Prüfumgebung. Das ist kein Debian-/Docker-Test.

Zum Zieltest in der normalen Ubuntu-24.04-WSL-Sitzung im aktuellen Git-Klon:

~~~bash
bash scripts/container-check.sh
~~~

Nur der ausdrücklich gewählte Conan-Buildweg benötigt ein passendes Remote. Der öffentliche ConanCenter-Endpunkt für qt/6.11.2 lieferte beim Check HTTP 404; qt/6.11.3 lieferte HTTP 200. Der Standardbuild verwendet weiterhin exakt Qt 6.11.2.

## Umfang

Implementiert sind technische Quellenverträge, Qt-Plugin-Registrierung, Catalog/Runtime, begrenzte ereignisgesteuerte Zustellung und Testadapter. SEN 0.7.1, produktbezogene FOMs, automatische Objektdiscovery, Szenariokatalog, fachliche Aggregation und GUI bleiben nachfolgende Schritte.
