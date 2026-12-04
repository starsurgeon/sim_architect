# SIM Backend - Schritt 1

Dieser erste Implementierungsschritt setzt die technische Basis der Backend-Schicht um: eigene Quellenverträge, eine versionierte Plugin-Grenze, einen ladenden Host und ein echtes Test-Backend als separate Bibliothek. Der Code ist C++17; der kleine binäre Vertrag ist zusätzlich als C11 verwendbar. Die Kommentare erklären insbesondere das Warum von Speicherbesitz, Lebensdauer, Thread-Regeln und Fehlerbehandlung.

## Was dieser Schritt liefert

| Bestandteil | Zweck |
|---|---|
| sim_types | Eigene Quellen-ID, Epoch und Sequenztypen |
| sim_source_api | Quellenneutrales C++-Interface für Lebenszyklus, Status und Diagnosen |
| sim_plugin_api | Versionierter C-Vertrag zwischen Host und Plugin-Bibliothek |
| sim_plugin_host | Laden, Prüfen, Erzeugen von Sessions und Übersetzung zum eigenen API |
| sim_backend_test | Ladbare Testbibliothek mit deterministischen Statusmeldungen und Heartbeats |
| sim-backend-probe | Konsolenprogramm zum Laden, Starten, Abfragen und Beenden eines Backends |

Die Bibliotheken besitzen getrennte öffentliche Include-Verzeichnisse. Das Probeprogramm ist ausschließlich mit dem Host verbunden. Die Testbibliothek wird erst zur Laufzeit über ihren Pfad geladen.

SEN-Verbindung, FOM-Mappings, Plugin-Auswahl anhand entdeckter Busobjekte sowie fachliche Feeds für Entitäten, Wetter und Kommunikation sind nachfolgende kleine Schritte. Im aktuellen Stand werden ausschließlich Quellenstatus und technische Diagnosen verarbeitet. Ein Heartbeat ist kein Funkspruch und keine fachliche Beobachtung. Qt, GUI, Datenaggregation und Präsentation sind ebenfalls spätere Schichten.

## Schnellstart mit deinen Werkzeugen

Der empfohlene Ablauf ist:

~~~text
MobaXterm -> WSL Ubuntu 24.04 -> Projekt im Linux-Dateisystem
                              |
VS Code unter Windows -> WSL -> Debian-12-Dev-Container
                              |
                     Docker Desktop mit WSL-2-Engine
~~~

Docker Desktop stellt die Engine bereit. Dein Ubuntu 24.04 unter WSL ist der Arbeitsbereich; der Container stellt Debian 12, GCC 12, CMake, Ninja, GDB und die Clang-Werkzeuge der Versionslinie 23 bereit. MobaXterm ist das Terminal, VS Code die IDE. Build und Debugging erfolgen im Dev Container, dessen Betriebssystem von der WSL-Distribution getrennt ist.

1. Docker Desktop starten und die WSL-2-Engine verwenden. Unter **Settings > Resources > WSL Integration** die gewünschte Distribution aktivieren. Vorhandene Einstellungen nur ändern, falls die Integration tatsächlich fehlt. Eine zusätzliche Docker-Engine innerhalb der Distribution wird für diesen Workflow nicht benötigt.
2. In MobaXterm eine Sitzung deines Ubuntu 24.04 unter WSL als normaler Benutzer öffnen. Mit **uname -s** prüfen: erwartet wird Linux. Das lokale MobaXterm-Terminal kann eine andere Shell-Umgebung sein.
3. Das Repository im Linux-Dateisystem klonen. Anschließend in dieser Ubuntu-WSL-Sitzung:

~~~bash
mkdir -p ~/src
git clone https://github.com/starsurgeon/sim_architect.git ~/src/sim-backend-step1
cd ~/src/sim-backend-step1
bash scripts/check-environment.sh
bash scripts/container-check.sh
~~~

Beim ersten Aufruf werden das Debian-Image und die Buildwerkzeuge heruntergeladen. Das Skript baut anschließend alle Ziele, führt CTest aus und startet die Probe. Der Container veröffentlicht keine Netzwerkports.

Erwartete Probeausgabe:

~~~text
plugin sim.backend.test
status 1 Starting | Test backend starting
status 2 Ready | Test backend ready
diagnostic 3 test.heartbeat | probe-source heartbeat 1
...
final Stopped
~~~

Zum Arbeiten in der IDE aus dieser WSL-Sitzung:

~~~bash
code .
~~~

In VS Code **Dev Containers: Reopen in Container** ausführen. Bei einem bereits vorhandenen Container nach Änderungen am Dockerfile **Dev Containers: Rebuild and Reopen in Container** wählen. Die mitgelieferte Konfiguration richtet den Containerbenutzer, CMake Tools, clangd und die C/C++-Erweiterung für GDB ein. clangd übernimmt Vervollständigung, Diagnosen und Formatierung; das parallele Microsoft-IntelliSense ist für dieses Projekt deaktiviert. Globale VS-Code-Einstellungen werden dafür nicht verändert.

- **Strg+Umschalt+B:** konfigurieren und bauen.
- **Tasks: Run Task > backend: test:** Tests ausführen.
- **F5:** Probe mit dem Test-Plugin unter GDB starten.
- Gut geeignete erste Breakpoints: PluginHost::create, Session::start, Session::poll sowie die Funktionen start/poll im Test-Backend. Für noch nicht geladene Plugin-Symbole kann GDB einen zunächst ausstehenden Breakpoint verwenden.

Der Quellordner liegt unter ~/src; Builddateien entstehen darin unter build/gcc12-debug. Das vermeidet einen C++-Build über die Windows-Dateisystemgrenze. Der Container läuft als Entwicklerbenutzer. Für CLI-Compose-Aufrufe übergibt das Skript dessen UID/GID; VS Code kann den Remote-Benutzer an die WSL-UID anpassen.

## Dieselben Schritte einzeln ausführen

In einer WSL-Sitzung im Projektordner:

~~~bash
export LOCAL_UID="$(id -u)" LOCAL_GID="$(id -g)"
docker compose build backend-dev
docker compose run --rm backend-dev cmake --preset gcc12-debug
docker compose run --rm backend-dev cmake --build --preset gcc12-debug
docker compose run --rm backend-dev ctest --preset gcc12-debug
docker compose run --rm backend-dev build/gcc12-debug/bin/sim-backend-probe \
  --plugin build/gcc12-debug/plugins/libsim_backend_test.so --polls 5
~~~

Der Dev Container verwendet denselben Dockerfile und dieselben CMake-Presets. In seinem VS-Code-Terminal werden die Programme direkt ausgeführt, ohne weitere docker-compose-Aufrufe:

~~~bash
bash scripts/build.sh
build/gcc12-debug/bin/sim-backend-probe \
  --plugin build/gcc12-debug/plugins/libsim_backend_test.so --polls 5
~~~

Alternativ ist ein direkter Build auf Debian 12 mit gcc-12, g++-12, cmake, ninja-build und python3 möglich. Dafür ebenfalls **bash scripts/build.sh** verwenden. Dieser Schritt hat ausschließlich Standardbibliotheksabhängigkeiten und wird direkt mit CMake gebaut.

## Für Junior-Entwickler: Reihenfolge beim Lesen

1. **libs/sim_source_api/include/sim/source/Backend.hpp:** Welche Informationen bietet ein Backend der Anwendung an? Hier dürfen keine SEN-, Qt- oder Betriebssystemtypen auftauchen.
2. **tools/backend_probe/main.cpp:** Wie nutzt ein Aufrufer ausschließlich diesen Vertrag? Beachte die Lebensdauer von Observer und Session.
3. **plugins/test_backend/TestBackend.cpp:** Wie setzt ein Backend den Vertrag um? Es speichert seinen eigenen Zustand und ruft Observer ausschließlich während poll auf.
4. **libs/sim_plugin_api/include/sim/plugin/abi.h:** Warum brauchen getrennte Bibliotheken eine kontrollierte binäre Grenze? Strings und Nachrichten sind hier geliehen; Handles werden nur im erzeugenden Modul zerstört.
5. **libs/sim_plugin_host/src/PluginHost.cpp:** Wie werden Laden, Versionsprüfung, Fehler und Kopieren der Daten in eigene C++-Typen gekapselt?
6. **tests/BackendTests.cpp:** Welche Fehlanwendungen werden bewusst geprüft? Die Tests verwenden echte ladbare Bibliotheken.

### Drei unterschiedliche Lebensdauern

- **Bibliothek:** wird pro kanonischem Pfad einmal geladen und bis zum Prozessende gehalten. Laufzeit-Unload und Hot-Replacement sind noch kein Bestandteil dieses Schritts.
- **Session:** wird im Plugin erzeugt und durch dieselbe Factory zerstört. Sie hat einen Erzeuger-Thread und genau einen Startlauf.
- **Nachricht:** gehört während des Callbacks dem Plugin. Der Host kopiert sie vor der Übergabe an das eigene C++-Interface. Wer die eigene Nachricht über den Callback hinaus behalten möchte, kopiert sie wiederum in seinen eigenen Speicher.

### Warum poll statt eines Threads im Test-Backend?

poll ist eine begrenzte Zustellstelle, keine Warteschleife und kein Taktgeber der SE. Der Host legt fest, wann er bereitstehende Nachrichten verarbeitet. Dadurch sind Callback-Kontext und Tests eindeutig. Das spätere SEN-Backend kann seine eigenen Runner betreiben und deren Ergebnisse intern puffern; es gibt hier ausschließlich eigene, bereits kopierte Nachrichten weiter. Ein GUI-Thread soll diesen Backend-Besitz später nicht übernehmen.

Das Test-Backend hält ausstehende Starting-/Ready-Meldungen zurück, wenn ein kleines Budget nur eine Meldung erlaubt. Pro weiterem poll entsteht höchstens ein Heartbeat. Die Grenze von 256 gilt gemeinsam für Status und Diagnosen. Deren gemeinsame Sequenz ordnet ausschließlich die Meldungen dieser Session-Epoch. Fachliche Datenfeeds erhalten später ihre eigenen Sequenz- und Zeitverträge.

### Exceptions und Thread-Regeln

start/poll/stop und die Zerstörung einer Session gehören in ihren Erzeuger-Thread. start/poll/stop werden aus einem Observer nicht erneut aufgerufen. Reine Statusabfragen sind zulässig. Ein Observer lebt mindestens bis zum Ende von stop.

Ein versehentlich falscher Thread wird bei normalen Methoden als Fehler gemeldet. Eine Zerstörung im falschen Thread oder innerhalb eines laufenden Callbacks ist eine Vertragsverletzung und beendet den Prozess; ein Destruktor kann diesen Fehler nicht per Exception an einen bereits laufenden Aufruf zurückgeben. Die späteren Runtime-Besitzer müssen diese Lebensdauer konstruktiv sicherstellen.

Exceptions dürfen die C-Grenze nicht passieren. Plugin-Funktionen übersetzen interne Fehler in SimErrorV1. Der Host fängt außerdem Observer-Exceptions im Callback-Trampolin ab und meldet sie erst nach Rückkehr aus dem Plugin. Die betroffene Session wird dabei beendet.

## Clang-Werkzeuge

Der Container installiert clangd, clang-format und clang-tidy aus der LLVM-23-Paketlinie. Der Build-Compiler bleibt GCC 12. Deine Formatkonfiguration ist übernommen; die Anpassungen an clangd und clang-tidy sind in [docs/TOOLING.md](docs/TOOLING.md) erklärt.

Nach dem Konfigurieren im Container:

~~~bash
python3 scripts/quality.py format
python3 scripts/quality.py tidy
python3 scripts/quality.py clangd-check
~~~

Zum Anwenden des Formatstils **python3 scripts/quality.py format --write** verwenden. In VS Code stehen entsprechende **backend: format check**, **backend: format apply**, **backend: clang-tidy** und **backend: clangd check** Tasks bereit. Formatierung beim Speichern gilt für C und C++.

## Tests

- **backend-contract:** Lebenszyklus, Budget, Quellenreihenfolge, Kopieren geliehener Strings, unabhängige Sessions, Thread-Vertrag und Fehlerfälle.
- **c-abi-header:** Der Plugin-Vertrag wird tatsächlich mit einem C11-Compiler verarbeitet.
- **backend-probe:** Ein ausführbares Programm lädt die Bibliothek, erhält Status/Diagnosen und beendet sie.
- **architecture:** Öffentliche Header und die fehlende Link-Abhängigkeit der Probe zu einem konkreten Backend werden geprüft.

Die Fehler-Plugins unter tests/fixtures sind absichtlich ungültig. Sie gehören ausschließlich zur Testkonfiguration.

Zusätzlicher Sanitizer-Lauf innerhalb des Linux-Containers:

~~~bash
cmake --preset gcc12-sanitize
cmake --build --preset gcc12-sanitize
ctest --preset gcc12-sanitize
~~~

Eine ausführliche Abgrenzung der hier bereits ausgeführten Prüfungen steht in VALIDATION.md.

## Installation als getrennte Bibliotheken

~~~bash
cmake --install build/gcc12-debug --prefix "$PWD/build/install"
build/install/bin/sim-backend-probe \
  --plugin build/install/lib/sim/plugins/libsim_backend_test.so --polls 3
~~~

Unter Debian kann CMAKE_INSTALL_LIBDIR je nach Plattform abweichen; im CMake-Installationsprotokoll steht der tatsächliche Pfad. Ein CMake-Verbraucher kann **find_package(SimBackend 0.1 CONFIG REQUIRED)** und **sim::plugin_host** verwenden. Die Build- und Installations-Include-Verzeichnisse sind pro Bibliothek getrennt.

## Bezug zur UML und nächster kleiner Schritt

Umgesetzt ist der technische Ausschnitt aus sim_types, sim_source_api, sim_plugin_host und einem Backend-Plugin. sim_plugin_api konkretisiert die bisher offene binäre Grenze als C-Funktionstabelle. Dieser erste SDK-Stand ist ein Reviewstand; daraus folgt noch keine unbegrenzte ABI-Kompatibilitätszusage für zukünftige Versionen. Das Betriebssystem, die Architektur und gegebenenfalls das interne SEN-SDK müssen weiterhin zum Plugin passen.

Als nächster kleiner Schritt folgt ein SEN-Backend, das ausschließlich verbindet, Busobjekte generisch entdeckt und seine Discovery intern verwaltet. Dafür werden die verfügbare SEN-Conan-Referenz und eine passende SE-Projekt-/Verbindungskonfiguration benötigt. Die Fähigkeit, anschließend typisierte Bindings spät nachzuladen, bleibt der in der UML ausdrücklich vorgesehene SEN-0.7.1-Machbarkeitstest. Erst darauf bauen konkrete Produkt-Mappings und fachliche Datenfeeds auf.

## Technische Referenzen

- [Docker Desktop mit WSL 2](https://docs.docker.com/desktop/features/wsl/)
- [Docker WSL Best Practices](https://docs.docker.com/desktop/features/wsl/best-practices/)
- [VS Code in WSL](https://code.visualstudio.com/docs/remote/wsl)
- [VS Code Dev Containers](https://code.visualstudio.com/docs/devcontainers/containers)
- [MobaXterm-Dokumentation](https://mobaxterm.mobatek.net/documentation.html)
- [MobaXterm WSL-Integration](https://blog.mobatek.net/post/mobaxterm-new-release-11.0/)
- [CMake MODULE-Bibliotheken](https://cmake.org/cmake/help/latest/command/add_library.html)

## Architekturmodell

Die vereinbarten UML-Sichten liegen unter [docs/architecture](docs/architecture). Das Verzeichnis enthält die PDF-Beschreibung, eine offline lesbare HTML-Version und editierbare PlantUML-Quellen mit SVG-Exporten.
