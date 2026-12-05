# Architektur 0.2: Qt lädt, eigene Verträge beschreiben die Daten

Drei unterschiedliche Aufgaben werden getrennt: die Bedeutung unserer Nachrichten, das Laden einer Bibliothek und die Zustellung zwischen Threads. Nur die beiden technischen Aufgaben verwenden QtCore. Die Anwendung besitzt ihre eigenen Verträge; SEN-/NETN-Typen bleiben später im jeweiligen Adapter.

## Aktuell implementierte Bibliotheken

~~~mermaid
flowchart BT
  Types[sim_types: eigene IDs]
  API[sim_source_api: Werte / Sink / Session / Factory]
  QtAPI[sim_qt_plugin_api: Q_DECLARE_INTERFACE]
  Runtime[sim_qt_runtime: Catalog / Runtime / Mailboxen]
  Plugin[Test-Plugin: QObject-Factory und C++-Session]
  Probe[Konsolenprobe mit QCoreApplication]
  API --> Types
  QtAPI --> API
  Runtime --> API
  Runtime --> QtAPI
  Plugin --> QtAPI
  Probe --> Runtime
~~~

Pfeile bedeuten Build-Abhängigkeiten. Die Probe und die Runtime linken kein konkretes Backend. Das Backend wird über QPluginLoader zur Laufzeit geladen. Ein späterer Datenkern hängt nur von eigenen fachlichen Verträgen ab. Ein späterer Qt-Präsentationsadapter bildet dessen Daten auf GUI-Modelle ab; QML bekommt keine Backend-Sessions oder SEN-Objekte.

## Was passiert beim Start?

1. Die Anwendung erstellt eine QCoreApplication, einen PluginCatalog und eine BackendRuntime im Fassaden-Thread.
2. inspect() liest IID, Vertragsversion, ID, Backend-Art und Capabilities aus den eingebetteten Qt-Metadaten. Dabei wird die Factory noch nicht instanziiert.
3. start() lässt den Catalog das Qt-Plugin laden und prüft das Factory-Interface mit qobject_cast. Fehler hierbei werden synchron als BackendError gemeldet.
4. Die Runtime hält eine Bibliotheks-Lease und plant create()/start() im eigenen Backend-QThread ein.
5. Die Session erhält einen shared_ptr<IBackendEventSink>. Das Test-Plugin startet einen echten std::thread als Producer.
6. publish() übergibt eine eigene Wertnachricht. Die Runtime weckt die Backend-Eventloop, prüft Quellen-ID/Epoch/Sequenz und stellt die Nachricht über eine zweite Mailbox an den Fassaden-Thread zu.
7. Dort wird events_ready(batch) ausgelöst. Die Probe schreibt die technischen Meldungen auf die Konsole.

~~~mermaid
sequenceDiagram
  participant F as Fassade / Anwendung
  participant C as PluginCatalog
  participant B as Backend-QThread
  participant P as Producer-Thread
  F->>C: Metadaten prüfen und Plugin laden
  F-->>B: create / start einplanen
  B->>B: Session erzeugen
  B->>P: Producer starten
  P-->>B: Eigene Nachricht + Mailbox-Wecken
  B->>B: Nachrichten prüfen
  B-->>F: Batch über zweite Mailbox
  F->>F: events_ready
  F-->>B: stop anfordern
  B->>P: Stoppen und Join
  B->>B: Session zerstören
  B-->>F: Abschlussdaten und finished
~~~

Es gibt keinen öffentlichen poll()-Aufruf. Die Runtime besitzt weiterhin Warteschlangen, Arbeitsbudgets und Stop-Regeln; sie werden durch eingehende Daten und Qt-Events ausgelöst. QPluginLoader selbst erzeugt keine Threads und verschiebt keine gewöhnlichen C++-Methodenaufrufe.

## Warum besitzt die Factory ein QObject, die Session aber nicht?

Qt erwartet ein Plugin-Wurzelobjekt. Dieses implementiert unser gewöhnliches IBackendFactory-Interface. Die Registrierung dafür liegt ausschließlich in sim_qt_plugin_api.

Das Wurzelobjekt lebt im Loader-Thread. Seine const-Factorymethoden sind ausdrücklich zustandslos/reentrant und dürfen keine QObject-Zustände verändern. create() erzeugt eine neue C++-Session im jeweiligen Backend-Thread. So können mehrere Runtime-Sessions dieselbe Factory nutzen, ohne ihren veränderlichen Zustand zu teilen.

Eine echte SEN-Session darf intern Qt-Objekte oder SEN-Runner verwenden. Sie muss deren jeweilige Ausführungskontexte selbst beachten. Qt-Warteschlangen machen fremde SEN-Zugriffe nicht automatisch threadsicher.

## Datenbesitz und Überlast

BackendEvent ist aktuell eine Variante aus SourceStatus und Diagnostic. Strings und IDs gehören dem Wert. publish() übernimmt ihn; es werden keine geliehenen SEN-Referenzen oder GUI-Zeiger transportiert.

Zwei begrenzte Mailboxen trennen Producer → Backend und Backend → Fassade. Standardkapazität: je 4096 wartende Nachrichten; ein Drain verarbeitet höchstens 64. Pro Mailbox ist ein Weckauftrag eingeplant. Bei Überlast wird die Session mit Failed beendet. Der einmalige Abschlussauftrag besitzt einen gesonderten Zustellweg, damit auch eine volle Datenqueue den Fehler nicht verschluckt.

Diese Regeln gelten für den aktuellen technischen Kanal. Fachliche Feeds erhalten eigene Regeln: Positionszustände können ggf. zusammengefasst werden; Funksprüche und Befehlsresultate benötigen andere Erhaltungs-/Reihenfolgeverträge. Weitere Queued Connections hinter events_ready werden durch unsere Mailboxen nicht automatisch begrenzt.

## Bibliothekslebensdauer und Versionierung

Der Catalog hält geladene Plugins nach kanonischem Dateipfad. Jede Runtime hält zusätzlich eine Lease. Erst nach Session-Zerstörung und Worker-Join fällt ihre Lease weg. Das Qt-Wurzelobjekt wird über den Loader verwaltet und nicht manuell gelöscht. Hot-Replacement von Bibliotheken ist kein Bestandteil dieses Schritts; Qt verwendet standardmäßig PreventUnloadHint.

IID und contractVersion identifizieren unseren Anwendungskontrakt. Qt prüft zusätzlich seine eigene Plugin-Kompatibilität. Eine C++-Schnittstelle mit STL-Werten setzt eine kompatible Toolchain, Standardbibliothek und Qt-Konfiguration voraus. Qt aus Conan muss shared=True sein. Änderungen der virtuellen Schnittstelle erfordern eine neue Vertragsversion und gemeinsam passende Binaries.

FOM-Änderungen werden später in Produktadaptern auf eigene Typen abgebildet. Weder Qt-Metadaten noch eine C-ABI ersetzen diese fachliche Übersetzung. Inkompatible gleichzeitig benötigte Bibliothekswelten wären gegebenenfalls durch getrennte Prozesse zu isolieren.

## Vorbereitet, aber noch nicht implementiert

- SEN-0.7.1-Verbindung und Bus-/Objekt-Discovery.
- Auswahl eines Produktplugins anhand von Objekttyp/FOM-Version.
- Fachliche Ports für Entitäten, Wetter, Kommunikation und Befehle.
- Zweite Datenquelle Szenariokatalog, Aggregation und Präsentationsmodelle.
- Qt Quick/QML-Oberfläche.

Die vorhandenen Metadaten sind der technische Ausgangspunkt für die spätere Auswahl. Aktuell wählt die Probe ein Plugin ausdrücklich per Dateipfad.

## Referenzen

- [Qt 6.11: Anwendungsplugins](https://doc.qt.io/qt-6.11/plugins-howto.html)
- [Qt 6.11: QPluginLoader und Metadaten](https://doc.qt.io/qt-6.11/qpluginloader.html)
- [Qt 6.11: Threads und QObjects](https://doc.qt.io/qt-6.11/threads-qobject.html)
