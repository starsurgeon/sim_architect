# SIM Backend – Qt-Plugins und Ereignisse

Stand 0.3.0: C++17, Qt **6.11.2**, CMake, Debian 12/GCC 12 als Zielumgebung. Seit 0.2 verwenden wir Qt-Plugins und ereignisgesteuerte Zustellung. 0.3.0 benennt die Session-Steuerung und Ereigniskanäle einheitlich und erklärt deren Verträge.

Der Prototyp enthält eine QtCore-Runtime, ein echtes ladbares Test-Plugin, einen Datenquellen-Thread, eine Konsolenprobe und Vertragstests. Er verarbeitet Quellenstatus und technische Diagnosen. SEN-0.7.1-Anbindung, Produkt-/FOM-Abbildung, fachliche Feeds, Datenaggregation und GUI werden anschließend schrittweise ergänzt.

## Bibliotheken

| Ziel | Aufgabe | Abhängigkeiten |
|---|---|---|
| sim::types | Eigene IDs, Epoch und Sequenztypen | C++17 |
| sim::source_api | Eigene Wertnachrichten, Sink, Session und Factory | types, C++17 |
| sim::qt_plugin_api | Dünne Registrierung des C++-Factory-Interfaces bei Qt | source_api, QtCore |
| sim::qt_runtime | PluginCatalog, BackendSessionController, Threads und QueuedEventChannel für begrenzte Zustellung | Eigene Verträge, QtCore |
| sim_backend_test | Ladbares Test-Plugin mit eigenem Datenquellen-Thread | Eigene Verträge, QtCore, Threads |

Die Probe ist nicht gegen ein konkretes Plugin gelinkt. Die Anwendung lädt es über seinen Dateipfad. Die eigenen Quellenverträge kennen weder Qt noch SEN.

## Einstieg für Entwickler

1. [Architektur](docs/ARCHITECTURE.md): Bibliotheken, Grenzen und implementierter Umfang.
2. [Ablauf Schritt für Schritt](docs/WORKFLOWS.md): Start, Ereignisse, Prüfung, Stop und Zerstörung.
3. [Gemeinsame Begriffe](docs/GLOSSARY.md), [Anforderungen](docs/REQUIREMENTS.md) und [Teameinstieg](docs/TEAM_GUIDE.md).
4. [Thread-Regeln und Stoppen](docs/THREADING.md): Welche Operation gehört in welchen Thread? Was garantiert finished()?
5. [Entscheidung für Qt-Plugins](docs/adr/0002-qt-plugins-events.md): Warum entfallen C-ABI und öffentliches poll()?
6. [Session-Steuerung und Ereigniskanäle](docs/adr/0003-session-control-event-channels.md): Benennung, Alternativen und Threadzahl.
7. [Werkzeuge](docs/TOOLING.md): clangd, clang-format, clang-tidy.
8. [Qt-Buildwege](docs/BUILDING.md): Container-SDK, direkter Quellbuild oder explizit Conan.
9. [Qt-Pretty-Printer und Attach](docs/DEBUGGING.md): Installation und lesbare Qt-Werte in GDB/VS Code.
10. [Gesamtbeschreibung als HTML/PDF](docs/architecture/README.md): implementierter Stand und fachliches Zielbild.
11. [Validierungsstand](VALIDATION.md): Tatsächlich geprüfte und noch offene Umgebungen.

Zum Lesen des Codes: zuerst Backend.hpp in sim_source_api, danach backend_probe/main.cpp, TestBackend.cpp und schließlich BackendSessionController.cpp. Die Kommentare erklären insbesondere Speicherbesitz, Threads, begrenzte Zustellung und Shutdown. Bei einem Update von 0.2.2 bitte die [Migration auf 0.3.0](docs/MIGRATION-0.3.md) beachten.

## WSL, Docker Desktop und VS Code

In deiner Ubuntu-24.04-WSL-Sitzung, z.B. über MobaXterm:

~~~bash
mkdir -p ~/src
git clone https://github.com/starsurgeon/sim_architect.git ~/src/sim_architect
cd ~/src/sim_architect
code .
~~~

Bei einem vorhandenen Klon im Projektordner **git pull --ff-only** verwenden. Das Projekt liegt damit im Linux-Dateisystem. Docker Desktop stellt die WSL-2-Engine bereit; der Dev Container liefert Debian 12, GCC 12, CMake, Ninja, GDB, Conan 2 und LLVM-23-Werkzeuge.

In VS Code **Dev Containers: Reopen in Container** wählen; nach Änderungen am Dockerfile **Rebuild and Reopen in Container**. clangd übernimmt Vervollständigung/Diagnosen/Formatierung; Microsoft C/C++ bleibt für GDB vorhanden.

## Qt ohne internen Conan-Server

Der Dev Container baut **QtCore 6.11.2 als Shared Library** aus dem offiziellen Qt-Quellarchiv. Die SHA-256-Prüfsumme ist im Buildskript festgelegt. Die SDK liegt im Container unter **/opt/qt/6.11.2**. Auf dem WSL-Host muss dafür kein Qt-Conan-Paket vorhanden sein.

Beim ersten Container-Neubau wird das etwa 48 MiB große Archiv heruntergeladen und QtCore kompiliert. Das dauert einige Minuten. Spätere Container-Builds verwenden die unveränderte Docker-Buildstufe aus dem Cache. GUI/QML-Module werden in dieser Backend-Stufe nicht benötigt.

Die normalen **gcc12-debug / gcc12-release / gcc12-sanitize**-Presets verwenden diese installierte SDK. Sie rufen Conan nicht auf. Conan ist im Container für weitere Pakete und die getrennten `gcc12-conan-*`-Presets weiterhin vorhanden.

**qt/6.11.2 war beim Check am 05.12.2026 im öffentlichen ConanCenter nicht verfügbar. --build=missing benötigt ein vorhandenes Rezept und kann dieses Problem nicht lösen.** Ein internes Rezept kann ausdrücklich mit dem Conan-Buildweg verwendet werden. Alle Details, einschließlich eines direkten WSL-Quellbuilds, stehen in [docs/BUILDING.md](docs/BUILDING.md).

## Bauen und ausführen

Im Terminal des Dev Containers:

~~~bash
bash scripts/build.sh
bash scripts/run-probe.sh
~~~

build.sh verwendet die installierte QtCore-SDK, konfiguriert CMake, baut und führt CTest aus. Die Probe empfängt automatisch drei Heartbeats, fordert das Stoppen an und endet nach **final Stopped**. Es gibt keine Poll-Schleife.

Die Schritte einzeln:

~~~bash
bash scripts/configure.sh gcc12-debug
cmake --build --preset gcc12-debug
bash scripts/test.sh gcc12-debug
~~~

Release: **bash scripts/build.sh gcc12-release**. Sanitizer: **bash scripts/build.sh gcc12-sanitize**. Die normalen Presets benötigen kein Conan-Profil.

Aus der normalen WSL-Sitzung ohne geöffneten Dev Container:

~~~bash
bash scripts/check-environment.sh
bash scripts/container-check.sh
~~~

Mit bereits anderweitig installiertem, kompatiblem Qt ist auch direktes CMake möglich:

~~~bash
cmake -S . -B build/local -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_PREFIX_PATH=/PFAD/ZU/QT-6.11.2
cmake --build build/local
ctest --test-dir build/local --output-on-failure
~~~

Die normalen gcc12-Presets lesen **SIM_QT_PREFIX**. Im Container ist diese Variable bereits gesetzt. Nur die ausdrücklich benannten gcc12-conan-*-Presets benötigen den erzeugten Conan-Toolchainpfad.

## VS Code und Analyse

- **Strg+Umschalt+B:** mit installierter QtCore-SDK konfigurieren und bauen.
- **backend: test:** Build und CTest.
- **F5:** Probe mit dem Test-Plugin unter GDB. Qt-Printer werden automatisch geladen; ein eigener Attach-Eintrag ist vorhanden.
- **backend: format check / format apply:** Formatstil prüfen/anwenden.
- **backend: clang-tidy / clangd check:** Produktionsdateien analysieren.

Nach dem Konfigurieren:

~~~bash
python3 scripts/quality.py format
python3 scripts/quality.py tidy
python3 scripts/quality.py clangd-check
~~~

Die mitgelieferte .clang-format bleibt deine Originalkonfiguration. Compilerstandard und Compile-Datenbank bestimmen C++17; LLVM 23 ist die Werkzeugversion.

## Qt-Pretty-Printer

Der Container installiert fest gepinnte KDevelop-Qt-Printer und lädt sie für GDB sowie für die VS-Code-Start-/Attach-Konfigurationen. Für einen bestehenden Container genügt im aktualisierten Projektordner **python3 tools/gdb/install_printers.py**; anschließend den neuen Debugger-Eintrag verwenden. [Details und Prüfbefehle](docs/DEBUGGING.md).

## Umfang und nächste Schritte

Die technische Richtung funktioniert mit QtCore ohne Qt Quick. Ein späterer Datenkern bleibt eine eigene Qt-/SEN-freie Bibliothek. Der Präsentationsadapter überträgt dessen Präsentationsdaten in GUI-Modelle und reicht typisierte Befehle zurück. SourceStatus und Diagnostic sind keine Flugzeug-, Wetter- oder Kommunikationsdaten.

Der PluginCatalog kann Metadaten ohne Instanziierung lesen. Automatische Auswahl anhand entdeckter SEN-Objekte, Suchpfade und produktbezogene FOM-Capabilities sind noch nicht implementiert. Die [Gesamtbeschreibung als HTML/PDF](docs/architecture/README.md) wurde vollständig aktualisiert: Teil A und Diagramme 13-15 beschreiben die implementierte Grundlage; Teil B und Diagramme 01-12 kennzeichnen das geplante fachliche Zielbild.
