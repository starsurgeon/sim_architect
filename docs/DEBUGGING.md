# Qt-Werte in GDB und VS Code lesbar anzeigen

Der [Ablaufleitfaden](WORKFLOWS.md) nennt geeignete Haltepunkte und ihre erwarteten Threads; die [Thread-Regeln](THREADING.md) erklären die Zuordnung.

## Was bisher fehlte

**-enable-pretty-printing** aktiviert GDB/MI-Pretty-Printing für den Debugger-Client. Es installiert keine Qt-Printer. Ohne passende Python-Printer zeigt GDB z.B. die Felder von QArrayDataPointer statt des Inhalts von QString.

Die Entwicklungsumgebung installiert jetzt die Qt-Printer aus KDevelop inklusive ihrer benötigten Qt-Creator-Brücke. Es wird keine vollständige KDevelop-/Qt-Creator-IDE installiert. Revision und SHA-256 aller zehn Quelldateien/Lizenztexte sind in **tools/gdb/qt-printers.lock.json** festgelegt; die Quelldateien werden unverändert übernommen.

## Normaler Ablauf mit dem Dev Container

Nach dem Aktualisieren des Repositorys in VS Code **Dev Containers: Rebuild and Reopen in Container** wählen. Die neue Entwicklungsstufe installiert die Printer unter **/opt/sim-debug/qt-printers**. Die vorhandene Qt-SDK-Buildstufe kann aus dem Docker-Cache wiederverwendet werden.

Der Container lädt sie über **/etc/gdb/gdbinit** für gewöhnliches GDB. Beide VS-Code-Konfigurationen laden den idempotenten Loader zusätzlich ausdrücklich und aktivieren GDB/MI-Pretty-Printing:

- **Backend Probe (Linux / Test-Plugin):** starten und debuggen.
- **Backend Probe (Attach / Linux / Qt-Printer):** einen bereits laufenden passenden Prozess auswählen. Es wird dabei kein Build gestartet und keine laufende Binary ersetzt.

Der Attach-Eintrag nennt die Probe als program-Pfad für die Symbole. Für ein anderes Programm muss dieser Pfad zur ausgewählten Prozess-Binary passen. Die normale Probe endet nach drei Heartbeats; zum schrittweisen Untersuchen ist bei ihr ein Start mit Haltepunkt meist leichter als ein später Attach.

## Bestehenden Container ohne Neubau nachrüsten

Die Installation kann im aktualisierten Projektordner als normaler Entwicklerbenutzer erfolgen:

~~~bash
python3 tools/gdb/install_printers.py
~~~

Das installiert nach **build/debugger/qt-printers**. Der Loader im Repository findet diesen Cache vor der systemweit installierten Variante. Die neuen VS-Code-Start-/Attach-Konfigurationen funktionieren damit auch im bisherigen Container. Die systemweite Terminal-GDB-Initialisierung kommt erst mit dem Image-Neubau hinzu.

Für eine schon laufende GDB-Sitzung im Container kann der Loader direkt geladen werden. In der VS-Code-Debugkonsole:

~~~text
-exec source /workspace/tools/gdb/load_qt_printers.py
-exec info pretty-printer
~~~

Im normalen GDB-Terminal dieselben Befehle ohne **-exec** verwenden. Bei abweichendem Projektpfad den absoluten Loader-Pfad anpassen. Bereits angelegte Watch-/Variablenobjekte ggf. neu anlegen; falls der bisherige Attach ohne GDB/MI-Pretty-Printing lief, den Debugger mit der neuen Attach-Konfiguration neu verbinden.

## Bewegungsdatenkern debuggen

Die zusätzliche `sim-motion-probe` verwendet eigene C++-Werte ohne Qt. Geeignete Haltepunkte sind `MotionApplication::on_motion`, `MotionStore::apply` und `MotionApplication::Impl::publish_changes`. Alle laufen in der Probe im Hauptthread. Der [Fachpfad-Leitfaden](MOTION_CORE.md) erklärt die Werte und Statuswechsel.

## Prüfen

Nach dem Neubau zeigt Folgendes im Container die Registrierung **sim-qt**:

~~~bash
gdb -q -batch -ex 'info pretty-printer'
~~~

Nach Installation in einem bestehenden Container explizit den Loader angeben:

~~~bash
gdb -q -batch -ex 'source tools/gdb/load_qt_printers.py' -ex 'info pretty-printer'
~~~

Für einen wirklichen Darstellungstest:

~~~bash
bash scripts/build.sh
python3 scripts/check_pretty_printers.py --program build/gcc12-debug/bin/sim-debug-values
~~~

Wenn GDB und das Printer-Verzeichnis beim CMake-Konfigurieren vorhanden sind, legt CTest denselben Test als **qt-pretty-printers** an. Er startet eine eigene Fixture, hält in **qt_pretty_printer_checkpoint** und prüft gültige Werte von QString, QByteArray, QStringList und QList<int>. Danach prüft er über GDB/MI auch die String-Darstellung und die Container-Kinder, wie sie ein Debugger-Client erhält. **debugger-setup** prüft zusätzlich Installation, Prüfsummenfehler, Pfadgrenzen, idempotentes Laden und beide VS-Code-Konfigurationen.

## Ausführung und Grenzen

Die Printer laufen im Python des Debuggers, nicht im Python der Anwendung. Debians GDB besitzt Python-Unterstützung; der Image-Build prüft das automatische Laden bereits mit einem kurzen GDB-Aufruf.

Der Loader registriert einmal pro GDB-Sitzung und ändert die **auto-load safe-path**-Einstellungen nicht. Eine ausdrücklich gesetzte Umgebungsvariable **SIM_QT_PRINTERS_DIR** wählt einen anderen Installationspfad. Danach werden der Projektcache und die Installation neben dem Loader bzw. unter /opt/sim-debug geprüft. Bereits aus einem anderen Verzeichnis geladene Qt-Printer erfordern einen GDB-Neustart, damit keine Implementierungen vermischt werden.

Getestet sind die vier genannten Qt-6.11.2-Typen. Weitere Typen hängen von der Unterstützung durch die Upstream-Printer ab. QObject-/QThread-Interna werden dadurch nicht automatisch zu einer vollständigen Property-Ansicht. Wegoptimierte oder noch nicht konstruierte Werte kann ein Printer nicht rekonstruieren; für eigenen Code das Debug-Preset verwenden. Eine neue Qt-Installation oder ein vollständiger Debug-Build von QtCore ist für die geprüften Werttypen nicht nötig.

Die Fixture wird mit eigenen Debugwerten gebaut. Ihre Kompilierung und Ausführung ist keine Messung des Produktionsverhaltens. Der echte Attach und die systemweite Debian-GDB-Initialisierung benötigen weiterhin einen Prüflauf in eurer WSL-/Containerumgebung.

## Quellen und Herkunft

- [KDevelop-Qt-Printer in der gepinnten Revision](https://github.com/KDE/kdevelop/tree/b3759e542cd7b53ac5d30d1b314231c06ee2a06a/plugins/gdb/printers)
- [GDB: systemweite Initialisierung](https://sourceware.org/gdb/current/onlinedocs/gdb.html/System_002dwide-configuration.html)
- [VS Code: C++-Debugger-Konfiguration](https://code.visualstudio.com/docs/cpp/launch-json-reference)
