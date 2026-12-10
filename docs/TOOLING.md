# Clang-Werkzeuge im Backend-Container

## Compiler und Analysewerkzeuge sind getrennt

Die Zielumgebung bleibt Debian 12 mit GCC 12 und C++17. clangd, clang-format und clang-tidy werden in der LLVM-23-Versionslinie aus der offiziellen Paketquelle apt.llvm.org installiert. Der konkrete Patchstand richtet sich nach dieser Paketquelle. Unversionierte Befehle zeigen im Container auf dieselbe Versionslinie; die Projektskripte verwenden die versionierten Namen.

Nach einer Änderung am Dockerfile den Dev Container neu bauen. In dessen Terminal prüfen:

~~~bash
clangd --version
clang-format --version
clang-tidy --version
g++-12 --version
cmake --preset gcc12-debug
~~~

## Übernommene Konfigurationen

| Datei | Übernahme und Anpassung |
|---|---|
| .clang-format | Der bereitgestellte Formatstil wird unverändert verwendet: zwei Leerzeichen, eigene BraceWrapping-Regeln und 120 Spalten. Standard: Latest betrifft das Formatwerkzeug, nicht den Build-Sprachstandard. |
| .clangd | Die GCC-Modulflags werden wie in der Vorlage entfernt. configure.sh kopiert die echte Datenbank des gewählten Presets nach build/ide; dadurch erhält auch die QML-Anwendung ihre QtQuick-Includes. Reflection-Flags und feste GCC-16-Pfade entfallen; GCC-12-Includes und Zielparameter ermittelt clangd über den freigegebenen Query-Driver. |
| .clang-tidy | Checkfamilien, Fehlerpolitik und Naming-Regeln bleiben erhalten. Der Header-Filter berücksichtigt absolute Pfade und unsere Ordner libs, plugins, tests und tools. Der Eintrag clang-diagnostic-unused-variable unter CheckOptions wurde entfernt: Er ist kein Check-Parameter; Compilerwarnungen kommen bereits aus der Compile-Datenbank. |

Die Konfigurationen ändern keine ursprünglichen Dateien in anderen Projekten. Projektbezogene Anpassungen werden hier gepflegt. Die Regeln gelten auch für neue öffentliche Header und Umbenennungen. Qt lädt unsere C++-Plugin-Factory; eine eigene binäre C-Plugin-Tabelle gibt es seit 0.2 nicht mehr.

## VS Code

Die Dev-Container-Konfiguration verwendet /usr/bin/clangd-23 mit Background-Index und clang-tidy-Diagnosen. Query-Driver ist auf /usr/bin/g++-12 und /usr/bin/gcc-12 begrenzt. Dadurch kann clangd die tatsächlich installierten GCC-Header ermitteln, ohne fremde Systempfade aus einem anderen Projekt zu übernehmen.

Die C/C++-Erweiterung bleibt für cppdbg und GDB installiert. Ihr IntelliSense ist auf Projektebene deaktiviert, damit nicht zwei Sprachserver gleichzeitig dieselben C++-Dateien analysieren. Die globale VS-Code-Konfiguration wird dabei nicht verändert.

Nach dem ersten CMake-Konfigurieren **clangd: Restart language server** ausführen, falls der Editor zuvor ohne Compile-Datenbank geöffnet wurde. Die Debug-Konfiguration und CMake-Tasks bleiben verfügbar.

## Stapelprüfung

~~~bash
python3 scripts/quality.py format             # nur prüfen
python3 scripts/quality.py format --write     # Formatierung anwenden
python3 scripts/quality.py tidy               # Produktions-TUs analysieren
python3 scripts/quality.py clangd-check       # Includes, Parser und Diagnosen prüfen
~~~

Die Formatprüfung erfasst auch Tests und öffentliche Header. clang-tidy analysiert im Standardlauf beide erzeugten fachlichen Anwendungen einschließlich gemeinsamem Store/Projektionsmotor und die Motion-Probe sowie Session-Steuerung, Test-Backend und Qt-Probe; die absichtlich fehlerhaften Plugin-Fehler-Fixtures werden über Vertragstests geprüft. Es gibt keine automatische clang-tidy-Codeänderung.

Die Fehlerpolitik aus .clang-tidy bleibt verbindlich. Nicht als Fehler konfigurierte Stil- und Modernisierungshinweise bleiben als Hinweise sichtbar. Qt-Makros und von moc erzeugte Dateien sind technische Infrastruktur. Fachliche Verträge bleiben davon getrennt; die Architekturprüfung sichert die Qt-/SEN-freien Header ab.

Der clangd-Prüfaufruf deaktiviert ausschließlich Refactoring-Selbsttests, die etwa ExtractFunction auf break/continue anwenden. Parser- und Diagnoseprüfungen bleiben aktiv. Diese Einstellung verändert den Editorserver nicht.

Für eine Analyse der gesamten Produktionsauswahl wird die Compile-Datenbank des normalen Qt-Builds verwendet. Die reine Kernkonfiguration enthält die Qt-Dateien nicht.

## Referenzen

- [LLVM-Paketquelle](https://apt.llvm.org/)
- [clangd-Konfiguration](https://clangd.llvm.org/config)
- [Systemheader und Query-Driver](https://clangd.llvm.org/guides/system-headers)
- [clang-tidy](https://clang.llvm.org/extra/clang-tidy/)

## QML-Anwendung analysieren

Nach bash scripts/build.sh gcc12-qml-debug verwendet clangd automatisch dessen echte Compile-Datenbank über build/ide. Die C++-Analyse der neuen Anwendung wird ausdrücklich gegen diesen Build aufgerufen:

~~~bash
python3 scripts/quality.py tidy --build-dir build/gcc12-qml-debug
python3 scripts/quality.py clangd-check --build-dir build/gcc12-qml-debug
cmake --build --preset gcc12-qml-debug --target sim_qml_ui_qmllint
~~~

Für die kombinierte SEN-/GUI-Variante entsprechend gcc12-sen-qml-debug verwenden. Die Auswahl der Datenbank ändert keine Prüf- oder Formatregeln.
