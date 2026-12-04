# Validierung des Backend-Schritts 1

Stand: 04.12.2026. Dieser Bericht trennt tatsächlich ausgeführte Prüfungen von vorbereiteten Linux-/Container-Prüfungen.

## Tatsächlich ausgeführt

| Prüfung | Umgebung / Ergebnis |
|---|---|
| C++17- und C11-Build | Windows, LLVM-MinGW / Clang 23.1.6, CMake 3.31.10, Ninja; erfolgreich |
| Backend-Vertrag | 54 Prüfungen mit echten ladbaren DLLs; erfolgreich |
| C-ABI-Header | Als C11 mit Größen-/Layoutprüfungen kompiliert und ausgeführt; erfolgreich |
| Konsolenprobe | Lädt das Test-Plugin, empfängt Starting/Ready und Diagnosen, endet mit Stopped; erfolgreich |
| Architekturprüfung | Öffentliche Header und Link-Abhängigkeit der Probe geprüft; erfolgreich |
| CTest | Vier Testsuiten, alle erfolgreich |
| CMake-Installation | Separate Headerverzeichnisse, Hostbibliothek, Plugin und Paketexport installiert; erfolgreich |
| Externer CMake-Verbraucher | Eigenes Projekt mit find_package(SimBackend 0.1) und sim::plugin_host gebaut und ausgeführt; erfolgreich |
| Compose-Konfiguration | docker compose config --quiet akzeptiert compose.yaml |
| JSON/Python-Dateien | Syntax geprüft; Shellskripte mit LF-Zeilenenden erstellt |
| Formatstil | Bereitgestellte .clang-format mit LLVM 23.1.6 angewendet; format --dry-run --Werror erfolgreich |
| clang-tidy | Konfiguration verifiziert; Analyse der drei Produktions-TUs mit LLVM 23.1.6 erfolgreich, keine als Fehler eingestuften Befunde |
| clangd | Alle drei Produktions-TUs mit lokaler Compile-Datenbank und LLVM 23.1.6 geprüft; jeweils 0 Fehler |

Die Codeformatierung folgt der bereitgestellten Projektkonfiguration. Nicht blockierende clang-tidy-Hinweise bleiben sichtbar; eine pauschale Warnungsfreiheit wird nicht behauptet. Maschinenbezogene Build-/Analyseprotokolle werden nicht versioniert.

## Linux und Entwicklungswerkzeuge

Debian-12-Dockerfile mit GCC 12 und LLVM-23-Werkzeugen, CMake-Presets, Compose-Service, VS-Code-Dev-Container, Build-/Testtasks und GDB-Startkonfiguration sind vorbereitet. Die Erweiterungen für WSL, Dev Containers, C/C++ und CMake Tools sind auf dem Windows-Rechner vorhanden.

Der Benutzer hat bestätigt, dass Docker Desktop mit WSL 2 läuft und die WSL-Distribution Ubuntu 24.04 ist. Aus dieser Agentensitzung wird der direkte WSL-Aufruf jedoch mit Wsl/E_ACCESSDENIED und der Docker-Engine-Zugriff mit permission denied abgewiesen. Die Engine-Pipe ließ sich über das verfügbare Freigabewerkzeug nicht als Dateipfad freigeben. Das ist keine Diagnose einer defekten WSL-/Docker-Installation.

Deshalb sind der Debian-12-/GCC-12-Build, die Linux-dlopen-Ausführung, Sanitizer, Shellausführung und die interaktive VS-Code-/MobaXterm-Nutzung hier noch nicht bestätigt. Ein Shell-Syntaxlauf über das lokale Git-Bash scheiterte ebenfalls an dessen Prozess-/Objektzugriff und ist nicht als erfolgreiche Prüfung gezählt.

Zum Zieltest in einer regulären WSL-Sitzung im Projektordner:

~~~bash
bash scripts/container-check.sh
~~~

Der zusätzliche Sanitizer-Lauf ist in README.md beschrieben. Ein aktueller Linux-Testnachweis kann anschließend als eigenes Testprotokoll ergänzt werden.

## Implementierter Umfang

Gemeinsame Quellenverträge, binäre Plugin-Grenze, ladender Host, Test-Backend, Probe und Tests. Der SEN-Produktadapter, echte Busverbindungen, FOM-Abbildungen und fachliche Datenfeeds folgen in weiteren kleinen Schritten. Diese Prüfungen weisen weder SEN-Late-Binding noch die Kompatibilität mit euren internen SEN-Conan-Paketen nach.
