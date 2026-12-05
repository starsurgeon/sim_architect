# Validierung von Backend 0.2

Stand: 05.12.2026. Dieser Bericht gehört zur Qt-Plugin-/Ereignisimplementierung. Die C-ABI-/C11-Tests aus 0.1 wurden mit dem entfernten Mechanismus abgelöst; die folgenden 54 Prüfungen sind die neuen Qt-Vertragstests.

## Tatsächlich ausgeführt

| Prüfung | Umgebung / Ergebnis |
|---|---|
| Qt 6.11.2 | QtCore als Shared Library aus dem offiziellen Qt-Quellarchiv gebaut; SHA-256 gegen die offizielle Prüfsumme geprüft |
| C++17-Build | Windows, LLVM-MinGW/Clang 23.1.6, CMake 3.31.10, Ninja, Qt 6.11.2; erfolgreich |
| Backend-Vertrag | 54 Prüfungen mit echten ladbaren Qt-Plugins und Producer-Threads; erfolgreich |
| Fehlerfälle | Fehlende Datei, falsche IID/Vertragsversion, fehlendes Factory-Interface, Start-/Factoryfehler, falsche Quellen-ID, beide Überlastwege, falscher Aufruferthread; erfolgreich |
| Lebensdauer | Mehrere Sessions, wiederholtes Stoppen, keine Zustellung nach finished, Zerstörung einer aktiven Runtime; erfolgreich |
| Konsolenprobe | Ohne Poll-Schleife: Statusmeldungen, drei automatische Heartbeats, final Stopped; erfolgreich |
| Architektur | Eigene Header Qt-/SEN-frei, Qt-Registrierung getrennt, kein statisches Linken gegen das Backend; erfolgreich |
| CTest | Drei Testsuiten, alle erfolgreich |
| ASan und UBSan | Eigener Projektcode und Plugins instrumentiert; alle drei Testsuiten erfolgreich, keine gemeldeten Befunde. QtCore selbst normal gebaut |
| CMake-Installation/Verbraucher | Eigenes Projekt mit find_package(SimBackend 0.2), sim::qt_runtime und installiertem Plugin gebaut/ausgeführt; erfolgreich |
| Formatstil | Bereitgestellte .clang-format unverändert; Formatprüfung mit LLVM 23.1.6 erfolgreich |
| clang-tidy | Produktionsdateien analysiert; keine als Fehler eingestuften Befunde. Nicht blockierende Hinweise bleiben sichtbar |
| clangd | Drei Produktionsdateien mit echter Qt-Compile-Datenbank geprüft; 0 Fehler |
| Compose-Konfiguration | docker compose config --quiet akzeptiert compose.yaml |

Die Speicherprüfung ergänzt die Lebensdauertests, ist aber kein allgemeiner Beweis der Race-Freiheit. ThreadSanitizer wurde nicht ausgeführt. Lokale maschinenbezogene Buildprotokolle und heruntergeladene Toolchains werden nicht versioniert.

## Noch nicht nachgewiesen

Der direkte WSL-Aufruf dieser Agentensitzung wird weiterhin mit Wsl/E_ACCESSDENIED und der Docker-Engine-Zugriff mit permission denied abgewiesen. Das ist keine Diagnose einer defekten Benutzerinstallation.

Daher sind Debian-12/GCC-12-Ausführung, Linux-Plugin-Laden, Container-Neubau und Auflösung eures Qt-Conan-Pakets im internen Remote hier nicht ausgeführt. Conanfile, GCC-12-Profil, Toolchain-Presets und Container-Skripte sind vorbereitet; Conan-Remote und persönliche Anmeldung müssen im Container verfügbar sein. Der native Prüflauf verwendete einen separaten offiziellen Qt-Quellbuild, nicht euer internes Conan-Paket.

Zum Zieltest in der normalen Ubuntu-24.04-WSL-Sitzung im aktuellen Git-Klon:

~~~bash
bash scripts/container-check.sh
~~~

Bei internen Conan-Paketen zuerst das Remote im Dev Container konfigurieren, wie in README.md beschrieben.

## Umfang

Implementiert sind technische Quellenverträge, Qt-Plugin-Registrierung, Catalog/Runtime, begrenzte ereignisgesteuerte Zustellung und Testadapter. SEN 0.7.1, produktbezogene FOMs, automatische Objektdiscovery, Szenariokatalog, fachliche Aggregation und GUI bleiben nachfolgende Schritte.
