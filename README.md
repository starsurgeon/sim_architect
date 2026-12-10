# SIM Backend – Qt-Plugins und Ereignisse

Stand 0.9.0: C++17, Qt **6.11.2**, CMake und Debian 12/GCC 12 als Zielumgebung. Eigene Feldschemas und der Qt-/SEN-freie Fachkern bilden die Grundlage. 0.7 verbindet typisierte Bewegungsports mit regulären Backend-Sessions. 0.8 ergänzt das lesende Qt-Präsentationsmodell; 0.9 zeigt diese Rollen in der optionalen QML-Anwendung SE Studio.

Der Prototyp enthält eine QtCore-Runtime, ein echtes ladbares Test-Plugin, einen Datenquellen-Thread, eine Konsolenprobe und Vertragstests. Die Qt-Probe verarbeitet Quellenstatus und Diagnosen. Die Motion-Probe zeigt feldweise Aggregation aus zwei Testquellen. Die optionale SEN-Referenzintegration liefert eigene Bewegungswerte an den Datenkern. Produkt-/FOM-Abbildung, dauerhafte SE-Verbindung und GUI folgen schrittweise.

Der aktuelle Fortschritt der beauftragten Schritte steht in [IMPLEMENTATION_STEPS.md](docs/IMPLEMENTATION_STEPS.md). Die Gesamtbeschreibung unterscheidet den fachlichen Entwurf und den umgesetzten Beobachtungs-/Planungsschnitt 0.6.0.

Die [SEN-Integration](docs/SEN_INTEGRATION.md) ist bis einschließlich der regulären Session-Anbindung 4e vom Benutzer bestätigt (1359bf7). Der neue [Qt-Präsentationsadapter](docs/QT_PRESENTATION.md) konsumiert eigene Fachansichten; seine Probe verbindet Testbackend, JSON-Katalog, Fachkern und Qt-Modell. Die [QML-Oberfläche SE Studio](docs/QML_STUDIO.md) zeigt Beobachtung und Planung getrennt, einschließlich Quellenende, Neustart und Fehlern. Die Basis bis 4f ist für c803aef vom Benutzer bestätigt. Produktsteuerung bleibt offen. Der normale Qt-/Kernbuild bleibt ohne SEN nutzbar.

![SE Studio mit getrennten Beobachtungs- und Planwerten](docs/images/studio-overview.png)

## QML-Oberfläche starten

Für WSLg im WSL-Projektverzeichnis den **Quick-Container neu bauen**:

~~~bash
docker compose -f compose.yaml -f compose.qml.yaml -f compose.wslg.yaml up -d --build
docker compose -f compose.yaml -f compose.qml.yaml -f compose.wslg.yaml exec backend-dev bash
bash scripts/build.sh gcc12-qml-debug
./build/gcc12-qml-debug/bin/sim-studio
~~~

Die Demo zeigt drei Katalogobjekte, davon eines mit laufenden synthetischen Messwerten. Planung bleibt davon getrennt. [QML_STUDIO.md](docs/QML_STUDIO.md) erklärt Bedienung, Schichtengrenzen, Abschluss, MobaXterm, VS Code und die kombinierte SEN-/Quick-Variante. Für diese UI ist erstmals Qt Quick erforderlich; der bisherige Core-Container allein genügt nicht.

## Fachliche Ausrichtung

Der [Fachmodellentwurf](docs/DOMAIN_MODEL.md) und die [drei Anwendungsfälle](docs/USE_CASES.md) führen die nächsten Schritte: Beobachten, Erzeugen anfordern sowie Bewegung durch Zielvorgabe oder direkte Zustandssetzung ändern. B-01/B-02 sind in 0.6.0 implementiert: Live-Beobachtung und Katalogplanung bleiben auch bei Quellenverlust getrennt. Erzeugen und die beiden Steueraktionen bleiben Entwurf.

## Bibliotheken

| Ziel | Aufgabe | Abhängigkeiten |
|---|---|---|
| sim::types | Eigene IDs, Epoch und Sequenztypen | C++17 |
| sim::source_api | Eigene Wertnachrichten, Sink, Session und Factory | types, C++17 |
| sim::qt_plugin_api | Dünne Registrierung des C++-Factory-Interfaces bei Qt | source_api, QtCore |
| sim::entities | Eigene Fachwerte, Beobachtungen, Planung und Fachports | types, C++17 |
| sim::state | Geprüfte Quellenbeiträge und Bindungslebensdauer | entities, C++17 |
| sim::presentation_api | Eigene Bewegungsansichten und Benachrichtigungsport | entities, C++17 |
| sim::application | Zuordnung, Feldauswahl, Projektion und getrennte Planungsansicht | Eigene Verträge, State und C++-Threadprüfung |
| sim::catalog_adapter | Begrenzter JSON-Dateiimport in eigene Planwerte | entities; QtCore ausschließlich privat |
| sim::qt_runtime | PluginCatalog, BackendSessionController, Threads und QueuedEventChannel für begrenzte Zustellung | Eigene Verträge, QtCore |
| sim::motion_runtime | MotionSessionController, typisierte Portbindung und Datenabschluss vor finished | qt_runtime, entities; keine SEN-/Plugin-Abhängigkeit |
| sim::qt_support | Gemeinsam verwendete fachneutrale Kanalmechanik | QtCore; keine eigenen Backend-/Fachtypen |
| sim::qt_presentation | Lesendes MotionWorkspaceModel mit eigenem Zustell- und Abschlussvertrag | presentation_api, QtCore; keine Backend-/Application-Abhängigkeit |
| sim_backend_test | Ladbares Test-Plugin mit eigenem Datenquellen-Thread | Eigene Verträge, QtCore, Threads |
| sim_motion_test | Reguläres Qt-Testbackend mit optionalem Bewegungsport | Eigene Factory-/Fachverträge, QtCore, Threads |
| sim_sen_demo_model | Optionales, generiertes SEN-Testprotokoll | Private Abhängigkeit von Reader und Testquelle |
| sim_sen_demo_adapter | Ausschließlich lesende SEN-Komponente, Abbildung in eigene Werte | Eigener Fachport; SEN und Testprotokoll privat |
| sim_sen_demo_fixture | Endliche Testsimulation und Zusammensetzen zweier SEN-Komponenten | Reader und Testprotokoll; unter tests/support |
| sim_sen_demo_plugin | Ladbares Qt-Testplugin für die SEN-Fixture | Fixture und QtCore; keine produktive Factory |
| sim_sen_multibus_plugin | Zusätzliche Testvariante mit zwei Bussen | Derselbe endliche Testport, Fixture und QtCore |
| sim_sen_session_plugin | Endliche SEN-Fixture als reguläre Backend-Session | Reguläre Factory plus Bewegungsfähigkeit; Fixture/SEN privat |

Die Probe ist nicht gegen ein konkretes Plugin gelinkt. Die Anwendung lädt es über seinen Dateipfad. Die eigenen Quellenverträge kennen weder Qt noch SEN.

Verbraucher des aktuellen SDK verwenden find_package(SimBackend 0.9 CONFIG REQUIRED) und bauen Anwendung und Plugins neu. Die Factory-IID bleibt Version 1; IBackendFactory/IBackendSession erhalten keine neuen virtuellen Methoden. Die optionale Bewegungsfähigkeit wird ausdrücklich an der Session geprüft.

## Bewegungsdatenkern ausführen

Im Dev Container nach **bash scripts/build.sh**:

~~~bash
./build/gcc12-debug/bin/sim-motion-probe
~~~

Die Probe zeigt eine Entität mit Werten aus zwei Quellen, einen Quellenverlust und eine Objektentfernung. Ein eigenständiger Build ohne Qt ist mit **-DSIM_BUILD_QT_BACKEND=OFF** möglich. [Regeln, Beispiel und Buildbefehle](docs/MOTION_CORE.md).

## Einstieg für Entwickler

1. [Fachmodell](docs/DOMAIN_MODEL.md), [Anwendungsfälle](docs/USE_CASES.md) und [Architektur](docs/ARCHITECTURE.md): fachlicher Entwurf und implementierter Umfang.
2. [Fachlicher Bewegungsdatenpfad](docs/MOTION_CORE.md), [Felder und Skalierung](docs/SCALING.md) sowie [ADR 0005](docs/adr/0005-schema-scaling.md).
3. [Ablauf Schritt für Schritt](docs/WORKFLOWS.md): Start, Ereignisse, Prüfung, Stop und Zerstörung.
4. [Gemeinsame Begriffe](docs/GLOSSARY.md), [Anforderungen](docs/REQUIREMENTS.md) und [Teameinstieg](docs/TEAM_GUIDE.md).
5. [Thread-Regeln und Stoppen](docs/THREADING.md): Welche Operation gehört in welchen Thread? Was garantiert finished()?
6. [Entscheidung für Qt-Plugins](docs/adr/0002-qt-plugins-events.md): Warum entfallen C-ABI und öffentliches poll()?
7. [Session-Steuerung und Ereigniskanäle](docs/adr/0003-session-control-event-channels.md): Benennung, Alternativen und Threadzahl.
8. [Werkzeuge](docs/TOOLING.md): clangd, clang-format, clang-tidy.
9. [Qt-Buildwege](docs/BUILDING.md): Container-SDK, direkter Quellbuild oder explizit Conan.
10. [Qt-Pretty-Printer und Attach](docs/DEBUGGING.md): Installation und lesbare Qt-Werte in GDB/VS Code.
11. [Gesamtbeschreibung als HTML/PDF](docs/architecture/README.md): implementierter Stand und fachliches Zielbild.
12. [Validierungsstand](VALIDATION.md): Tatsächlich geprüfte und noch offene Umgebungen.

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

Beim ersten Container-Neubau wird das etwa 48 MiB große Archiv heruntergeladen und QtCore kompiliert. Das dauert einige Minuten. Spätere Container-Builds verwenden die unveränderte Docker-Buildstufe aus dem Cache. GUI/QML-Module werden in dieser Backend-Stufe nicht benötigt. Für die Oberfläche gibt es den zusätzlichen Quick-Container; siehe unten.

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

Der Bewegungsdatenkern bleibt ohne Qt/SEN baubar. sim::qt_presentation überträgt eigene Workspace-Ansichten in Qt-Rollen; QML verwendet ausschließlich dieses Modell und den privaten Anwendungscontroller für Start, Stop und Schließen. Der Fachkern erhält keine QVariantMaps. Benutzerbefehle brauchen gesonderte Verträge. SourceStatus und Diagnostic bleiben technische Meldungen.

Der PluginCatalog kann Metadaten ohne Instanziierung lesen. Automatische Auswahl anhand entdeckter SEN-Objekte, Suchpfade und produktbezogene FOM-Capabilities sind noch nicht implementiert. Die [Gesamtbeschreibung als HTML/PDF](docs/architecture/README.md) wurde vollständig aktualisiert: Teil A enthält den fachlichen Entwurf mit Sichten 18/20 und den bereits implementierten Beobachtungsablauf in Sicht 19. Teil B und Sichten 13-17, 19 und 21 beschreiben die implementierte Grundlage; Teil C und Sichten 01-12 das geplante Gesamtzielbild.
