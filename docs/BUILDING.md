# Qt 6.11.2 beziehen und das Backend bauen

## Warum der bisherige Conan-Aufruf scheiterte

Conan unterscheidet ein Rezept von einem passenden Binärpaket. --build=missing kann ein fehlendes Binary aus einem vorhandenen Rezept bauen. Fehlt bereits qt/6.11.2 als Rezept in allen konfigurierten Remotes, gibt es nichts zu bauen.

Am 05.12.2026 liefert der offizielle ConanCenter-Endpunkt für qt/6.11.2 HTTP 404. Für qt/6.11.3 ist ein Rezept vorhanden; auch die aktuelle Rezeptliste führt 6.11.3. Das Projekt bleibt bei der angeforderten Version 6.11.2. Ein Wechsel des Patchlevels ist eine gesonderte Entscheidung.

Der Standardbuild wurde deshalb von Conan entkoppelt. QtCore kommt aus dem offiziellen, fest gepinnten Qt-Quellarchiv. WSL-Host, Container und Windows besitzen getrennte Paket-/Installationsumgebungen; ein Paket auf einem anderen Entwicklungsrechner wird nicht automatisch verfügbar.

## Reiner Datenkern ohne Qt

Seit 0.4.0 kann der Bewegungsdatenkern eigenständig konfiguriert werden:

~~~bash
cmake -S . -B build/core-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIM_BUILD_QT_BACKEND=OFF
cmake --build build/core-debug
ctest --test-dir build/core-debug --output-on-failure
~~~

Dieser Build sucht keine Qt-SDK und exportiert die reinen Kernbibliotheken. Der bisherige Qt-Backend-Build bleibt standardmäßig eingeschaltet. Details stehen in [MOTION_CORE.md](MOTION_CORE.md).

## Empfohlen: SDK im Dev Container

Im Container-Neubau läuft eine eigene qt-builder-Stufe unter Debian 12/GCC 12:

1. Offizielles qtbase-everywhere-src-6.11.2.tar.xz herunterladen.
2. Gegen SHA-256 **5b2e00eccaf5a4d8c14134ffa0ea8dfd0a35ae1ffc7f8d87fa4305a1ed23cf22** prüfen.
3. QtCore als Shared Library mit den zugehörigen moc-/rcc-Werkzeugen bauen. GUI, Netzwerk, SQL und andere hier unbenötigte Module bleiben abgeschaltet; notwendige kleine Drittbibliotheken stammen aus dem Qt-Archiv.
4. Die installierte SDK nach /opt/qt/6.11.2 in das Entwicklungsimage übernehmen. Quellen und Qt-Buildobjekte bleiben in der Builder-Stufe.

Damit benötigt der WSL-Host nur den Projektklon und den Zugriff auf Docker Desktop. In VS Code nach dem Update **Dev Containers: Rebuild and Reopen in Container** wählen.

Im Container-Terminal:

~~~bash
bash scripts/build.sh
bash scripts/run-probe.sh
~~~

Aus der normalen WSL-Sitzung ist **bash scripts/container-check.sh** der entsprechende Komplettlauf. Beim ersten Image-Build werden rund 48 MiB Qt-Quellen geladen und kompiliert; Folge-Builds nutzen den Docker-Layercache. Standardmäßig laufen zwei Qt-Buildjobs. Bei Bedarf kann **docker compose build --build-arg QT_BUILD_JOBS=4 backend-dev** verwendet werden.

## Alternative: Qt direkt in WSL bauen

Dieser Weg ist für Arbeit ohne Container gedacht. Er installiert eine lokale SDK ohne Conan. CMake ab 3.25, Ninja, Python 3 mit LZMA-Unterstützung, CA-Zertifikate sowie gcc-12/g++-12 müssen in dieser WSL-Distribution vorhanden sein. Er verwendet deren Compiler und damit deren Betriebssystemumgebung; ein Ubuntu-WSL-Build ist kein Debian-12-Test.

Im Projektordner:

~~~bash
python3 scripts/build_qt.py \
  --prefix "$HOME/.local/qt/6.11.2" \
  --work-dir "$PWD/build/qt-source" \
  --cc /usr/bin/gcc-12 --cxx /usr/bin/g++-12 --jobs 2
export SIM_QT_PREFIX="$HOME/.local/qt/6.11.2"
bash scripts/build.sh
bash scripts/run-probe.sh
~~~

Der Quell-/Buildcache wird wiederverwendet; das Archiv wird vor Verwendung geprüft. Das Skript benötigt keine Administratorrechte für diesen lokalen Installationspfad. Eine vorhandene kompatible Shared-Qt-6.11.2-Installation kann ebenfalls über SIM_QT_PREFIX angegeben werden.

## Optional: internes Conan-Rezept verwenden

Conan bleibt ausdrücklich wählbar. conanfile.txt fordert qt/6.11.2 mit shared=True; ein Remote mit diesem Rezept muss vorhanden sein. Zugangsdaten gehören in die persönliche Conan-Konfiguration. Der Container hält seinen Conan-Cache unter /workspace/build/conan-home.

Mit korrekt konfiguriertem Remote:

~~~bash
bash scripts/build.sh gcc12-conan-debug
bash scripts/run-probe.sh gcc12-conan-debug
~~~

Die weiteren Presets heißen gcc12-conan-release und gcc12-conan-sanitize. Host-/Buildprofile liegen unter conan/profiles/gcc12. Ein fehlendes Rezept wird nicht stillschweigend durch eine andere Qt-Version ersetzt.

## Buildverzeichnisse und Cache-Wechsel

SDK-Builds verwenden build/gcc12-debug usw.; Conan-Builds verwenden build/gcc12-conan-debug usw. Dadurch teilen die beiden Verfahren keinen CMake-Cache. configure.sh erkennt außerdem den ersten Wechsel eines vorhandenen alten Buildordners und konfiguriert diesen einmal mit **cmake --fresh**. Dabei werden CMake-Cacheinformationen neu erzeugt; Quellen bleiben erhalten.

SIM_QT_PREFIX dient der SDK-Suche. Conan-Presets unterdrücken diesen SDK-Suchpfad und verwenden ihre explizite Toolchain. Die Test-/Probe-Skripte aktivieren conanrun.sh nur bei den Conan-Presets. Die SDK-Binaries finden Qt über den von CMake gesetzten Build-RPATH.

configure.sh legt zusätzlich die echte Compile-Datenbank des zuletzt gewählten Presets unter build/ide ab. Dies ist der feste Suchpfad von .clangd; Compiler-/Formatregeln bleiben erhalten. Wer CMake direkt statt über das Skript konfiguriert, kopiert dessen compile_commands.json anschließend dorthin. Die jeweiligen Buildcaches bleiben getrennt.

Die [QML-Oberfläche SE Studio](QML_STUDIO.md) verwendet seit 0.9.0 einen zusätzlichen Quick-Container und gcc12-qml-debug. Der minimale Core-SDK-Build bleibt die Backend-Variante. Für einen direkten Quellbuild kann scripts/build_qt.py mit --modules quick aufgerufen werden; unter Linux werden zusätzlich die im Dockerfile genannten XCB-/Fontconfig-Entwicklungspakete benötigt. Dabei wird QtDeclarative 6.11.2 über ein eigenes geprüftes Archiv ergänzt.

## Korrektur des Linux-Quick-Builds: Fontconfig und FreeType

Der erste Benutzerlauf des GUI-Containerbaus erreichte am 10.12.2026 die QtBase-Konfiguration und brach dort ab: Fontconfig war eingeschaltet, gleichzeitig war System-FreeType ausdrücklich ausgeschaltet. Qt 6.11.2 verlangt in src/gui/configure.cmake für Fontconfig die Bedingung NOT APPLE AND NOT WIN32 AND QT_FEATURE_system_freetype AND Fontconfig_FOUND. Installierte Fontconfig-Pakete allein beheben diese widersprüchliche Optionskombination nicht.

Der Linux-Quick-Build verwendet deshalb jetzt FEATURE_system_freetype=ON zusammen mit FEATURE_fontconfig=ON. Die Builder-Stufe installiert libfreetype-dev ausdrücklich; die GUI-Laufzeitstufe enthält libfreetype6. Die Pakete sind in [Debian 12 als Entwicklungspaket](https://packages.debian.org/bookworm/libfreetype-dev) und [Laufzeitbibliothek](https://packages.debian.org/bookworm/libfreetype6) verfügbar. Windows behält die gebündelte FreeType-Version. Die erzeugten Core-Befehle und die Windows-Quick-Befehle sind unverändert.

Nach Übernahme der Korrektur im WSL-Projektverzeichnis denselben Containerbefehl erneut ausführen:

~~~bash
docker compose -f compose.yaml -f compose.qml.yaml -f compose.wslg.yaml up -d --build
~~~

Durch den geänderten gemeinsamen Buildhelfer wird auch die QtCore-Builder-Stufe einmal erneut ausgeführt. Der neue Regressionstest erkennt die bisherige Linux-Fehlkonfiguration. Ein erfolgreicher vollständiger Linux-Containerbau ist damit noch nicht nachgewiesen; tatsächliche Prüfergebnisse stehen in [VALIDATION.md](../VALIDATION.md).

## Quellen

- [Conan: Rezeptauflösung und --build](https://docs.conan.io/2/reference/commands/install.html)
- [Aktuelle Qt-Rezeptversionen in ConanCenter](https://github.com/conan-io/conan-center-index/blob/master/recipes/qt/config.yml)
- [Offizielles Qt-6.11.2-Quellarchiv](https://download.qt.io/archive/qt/6.11/6.11.2/submodules/)
- [Offizielle SHA-256-Datei](https://download.qt.io/archive/qt/6.11/6.11.2/submodules/qtbase-everywhere-src-6.11.2.tar.xz.sha256)
