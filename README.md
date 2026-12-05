# SIM Backend – Qt-Plugins und Ereignisse

Stand 0.2: C++17, Qt **6.11.2**, CMake, Debian 12/GCC 12 als Zielumgebung. Diese Stufe ersetzt den selbst entwickelten C-Plugin-Lader und das öffentliche poll() durch Qt-Plugins und ereignisgesteuerte Zustellung.

Der Prototyp enthält eine QtCore-Runtime, ein echtes ladbares Test-Plugin, einen Producer-Thread, eine Konsolenprobe und Vertragstests. Er verarbeitet Quellenstatus und technische Diagnosen. SEN-0.7.1-Anbindung, Produkt-/FOM-Abbildung, fachliche Feeds, Datenaggregation und GUI werden anschließend schrittweise ergänzt.

## Bibliotheken

| Ziel | Aufgabe | Abhängigkeiten |
|---|---|---|
| sim::types | Eigene IDs, Epoch und Sequenztypen | C++17 |
| sim::source_api | Eigene Wertnachrichten, Sink, Session und Factory | types, C++17 |
| sim::qt_plugin_api | Dünne Registrierung des C++-Factory-Interfaces bei Qt | source_api, QtCore |
| sim::qt_runtime | PluginCatalog, BackendRuntime, Threads und begrenzte Mailboxen | Eigene Verträge, QtCore |
| sim_backend_test | Ladbares Test-Plugin mit eigenem Producer | Eigene Verträge, QtCore, Threads |

Die Probe ist nicht gegen ein konkretes Plugin gelinkt. Die Anwendung lädt es über seinen Dateipfad. Die eigenen Quellenverträge kennen weder Qt noch SEN.

## Einstieg für Entwickler

1. [Architektur und Ablauf](docs/ARCHITECTURE.md): Was macht der Loader, was macht die Runtime und wo bleibt der spätere Datenkern?
2. [Thread-Regeln und Stoppen](docs/THREADING.md): Welche Operation gehört in welchen Thread? Was garantiert finished()?
3. [Entscheidung für Qt-Plugins](docs/adr/0002-qt-plugins-events.md): Warum entfallen C-ABI und öffentliches poll()?
4. [Werkzeuge](docs/TOOLING.md): clangd, clang-format, clang-tidy.
5. [Validierungsstand](VALIDATION.md): Tatsächlich geprüfte und noch offene Umgebungen.

Zum Lesen des Codes: zuerst Backend.hpp in sim_source_api, danach backend_probe/main.cpp, TestBackend.cpp und schließlich BackendRuntime.cpp. Die Kommentare erklären insbesondere Speicherbesitz, Threads, begrenzte Zustellung und Shutdown.

## WSL, Docker Desktop und VS Code

In deiner Ubuntu-24.04-WSL-Sitzung, z.B. über MobaXterm:

~~~bash
mkdir -p ~/src
git clone https://github.com/starsurgeon/sim_architect.git ~/src/sim_architect
cd ~/src/sim_architect
code .
~~~

Bei einem vorhandenen Klon im Projektordner **git pull --ff-only** verwenden. Das Projekt liegt damit im Linux-Dateisystem. Docker Desktop stellt die WSL-2-Engine bereit; der Dev Container liefert Debian 12, GCC 12, CMake, Ninja, GDB, Conan 2 und LLVM-23-Werkzeuge.

In VS Code **Dev Containers: Reopen in Container** wählen; nach dieser Dockerfile-Änderung **Rebuild and Reopen in Container**. clangd übernimmt Vervollständigung/Diagnosen/Formatierung; Microsoft C/C++ bleibt für GDB vorhanden.

## Qt aus Conan beziehen

Das Projekt benötigt **qt/6.11.2 mit shared=True**. Dynamische Qt-Plugins setzen eine dynamisch gelinkte Qt-Laufzeit voraus. Die Factory-Schnittstelle wird mit derselben kompatiblen C++-/Qt-Konfiguration wie die Anwendung gebaut. Conanfiles enthalten keine Zugangsdaten.

Der Container verwendet **/workspace/build/conan-home** als Cache. Er liegt im Git-ignorierten, beschreibbaren Projekt-Buildordner und überlebt einen Container-Neubau. Vorhandene Conan-Remotes aus Windows/WSL werden nicht automatisch in diesen Cache übernommen.

Falls euer Qt-Paket aus einem internen Remote kommt, dieses einmal **im Container** konfigurieren und dort über **conan remote login** anmelden. Remote-URL und Paketoptionen entsprechen eurer Infrastruktur. Beispiel mit durch eure Angaben zu ersetzenden Werten:

~~~bash
conan remote add firmenpakete https://EURE-CONAN-REMOTE-URL
conan remote login firmenpakete EUER-BENUTZERNAME
~~~

Der Paketname steht in conanfile.txt. Falls euer Paket User/Channel oder andere Optionen verwendet, dort bzw. im Hostprofil anpassen. Voreingestellt sind das reguläre Qt-Paket und shared=True; GUI/QML-Module werden in dieser Backend-Stufe weder gelinkt noch verwendet. **--build=missing** erlaubt einen Paketbuild, wenn kein passendes Binary verfügbar ist; ein vollständiger Qt-Build kann entsprechend dauern und Systemabhängigkeiten der gewählten Paketoptionen erfordern.

## Bauen und ausführen

Im Terminal des Dev Containers:

~~~bash
bash scripts/build.sh
source build/conan/Debug/conanrun.sh
build/gcc12-debug/bin/sim-backend-probe \
  --plugin build/gcc12-debug/plugins/libsim_backend_test.so
~~~

build.sh bezieht die Abhängigkeiten, konfiguriert CMake, baut und führt CTest aus. Die Probe empfängt automatisch drei Heartbeats, fordert das Stoppen an und endet nach **final Stopped**. Es gibt keine Poll-Schleife.

Die Schritte einzeln:

~~~bash
bash scripts/configure.sh gcc12-debug
cmake --build --preset gcc12-debug
bash scripts/test.sh gcc12-debug
~~~

Release: **bash scripts/build.sh gcc12-release**. Sanitizer: **bash scripts/build.sh gcc12-sanitize**. Die Conan-Profile für Host und Build sind ausdrücklich angegeben; ein globales Defaultprofil ist nicht erforderlich.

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

Die gcc12-Presets erwarten ausdrücklich den vorher erzeugten Conan-Toolchainpfad. Für eine andere Qt-Installation deshalb einen eigenen Buildordner wie oben verwenden.

## VS Code und Analyse

- **Strg+Umschalt+B:** Conan-Abhängigkeiten beziehen, konfigurieren, bauen.
- **backend: test:** Build und CTest.
- **F5:** Probe mit dem Test-Plugin unter GDB.
- **backend: format check / format apply:** Formatstil prüfen/anwenden.
- **backend: clang-tidy / clangd check:** Produktionsdateien analysieren.

Nach dem Konfigurieren:

~~~bash
python3 scripts/quality.py format
python3 scripts/quality.py tidy
python3 scripts/quality.py clangd-check
~~~

Die mitgelieferte .clang-format bleibt deine Originalkonfiguration. Compilerstandard und Compile-Datenbank bestimmen C++17; LLVM 23 ist die Werkzeugversion.

## Umfang und nächste Schritte

Die technische Richtung funktioniert mit QtCore ohne Qt Quick. Ein späterer Datenkern bleibt eine eigene Qt-/SEN-freie Bibliothek. Der Präsentationsadapter überträgt dessen Präsentationsdaten in GUI-Modelle und reicht typisierte Befehle zurück. SourceStatus und Diagnostic sind keine Flugzeug-, Wetter- oder Kommunikationsdaten.

Der PluginCatalog kann Metadaten ohne Instanziierung lesen. Automatische Auswahl anhand entdeckter SEN-Objekte, Suchpfade und produktbezogene FOM-Capabilities sind noch nicht implementiert. Die bisherigen UML-Unterlagen bleiben als historischer Entwurf erhalten; [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) und die neuen Diagramme 13/14 beschreiben diesen Implementierungsstand.
