# Thread-Vertrag, Reihenfolge und Shutdown

Stand 0.9.0. Diese Regeln sind der Vertrag der aktuellen Implementierung. [WORKFLOWS.md](WORKFLOWS.md) erklärt ihren Ablauf; [ADR 0003](adr/0003-session-control-event-channels.md) begründet die Aufteilung.

## Zuständigkeiten

| Kontext | Ausschließlich dort |
|---|---|
| Thread der Backend-Steuerung | `PluginCatalog`, Plugin-Wurzelobjekt, öffentliche `BackendSessionController`-Aufrufe und dessen Signale |
| Session-Ausführungsthread je Controller | Session erzeugen, starten, stoppen und zerstören; Eingangsereignisse prüfen |
| Adaptereigene Datenquellen-Threads | Fremde Daten im erlaubten Kontext empfangen, in eigene Werte kopieren und `publish()` aufrufen |
| Qt-Modell-/GUI-Thread | Präsentationsmodell ändern; SE Studio führt hier auch die private Anwendungsverdrahtung aus |

In der Probe sind Hauptthread, Qt-Core-Eventloop und Thread der Backend-Steuerung identisch. `QueuedEventChannel` besitzt keinen Thread. Das `QThread`-Objekt selbst lebt bei der Steuerung; sein `session_context` wird dem verwalteten Ausführungsthread zugeordnet.

Catalog und Controller benötigen denselben QObject-Thread. Gewöhnliche direkte Methodenaufrufe wechseln den Thread nicht. Ein Aufruf aus einem anderen Thread meldet `BackendError`. Zerstörung im falschen Thread ist ein Programmierfehler und beendet den Prozess. Ein fremder Qt-Aufrufer muss den Auftrag zunächst per Queued Connection in den Thread der Steuerung überführen.

`IBackendFactory::create()` ist die ausdrücklich reentrante Ausnahme: Sie läuft im Session-Ausführungsthread und darf keinen veränderlichen QObject-Zustand der Factory verwenden. Alle veränderlichen Backend-Zustände gehören einer Session.

Das optionale SessionSetup läuft nach create und vor start im selben Session-Ausführungsthread. Es darf eigene threadfähige Fachports binden, aber keine GUI-/Factory-QObject-Zustände lesen. Die Session muss stop auch vor start und nach einem fehlgeschlagenen Setup vertragen. Die neue MotionSessionController enthält genau eine generische Steuerung und erzeugt keinen weiteren Session-Thread.

![Threadrollen und Zustellziele](architecture/diagrams/15_thread_contexts.svg)

## Warum aktuell drei Threads? Geht es mit zwei?

Der Normalpfad der Testquelle verwendet Hauptthread, Session-Ausführungsthread und einen zusätzlichen Datenquellen-Thread. Dieser dritte Thread demonstriert absichtlich eine fremde Threadquelle; er ist keine Mindestanforderung an jedes Backend.

Zwei Threads wären möglich, wenn Datenempfang oder Datenerzeugung in die Eventloop des Session-Ausführungsthreads integriert werden können. Beim Test-Backend wäre beispielsweise eine dort betriebene Timerquelle denkbar. Das ist eine mögliche spätere Alternative, keine Änderung dieses Standes.

Besitzt die Backend-Bibliothek zwingend eigene Threads, müssen deren Kontextregeln beachtet werden. Die Session-Steuerung bleibt davon unabhängig. Eine dauerhaft blockierende Empfangsschleife verhindert im selben Thread die Bearbeitung eingereihter Stop-Aufträge. `start()` und andere Session-Operationen müssen die Eventloop wieder freigeben.

Bibliotheken, Plugins, SEN-Busse und fachliche Schichten legen für sich keine Threadzahl fest. Aktuell erzeugt allerdings jeder Controller genau einen eigenen Session-Ausführungsthread. Zwei Controller mit je einem Test-Datenquellen-Thread bedeuten entsprechend mehr Threads. Eine geteilte Worker-Ausführung ist noch nicht implementiert.

## Zustellung und Datenbesitz

`publish()` ist die ausdrücklich aus Datenquellen-Threads aufrufbare Ereignisoperation. Mehrere Datenlieferanten einer Quelle müssen Sequenzvergabe und `publish()` gemeinsam ordnen. Der Kanal serialisiert Queue-Zugriffe, er repariert keine davor widersprüchlich vergebenen Sequenzen.

Der Wert besitzt seine Daten. Der `QueuedEventChannel` schützt seine Queue und das Einplanen der Zustellung mit einem Mutex. Die Empfängerverarbeitung läuft außerhalb dieses Mutex im Thread des Zielobjekts. Es gibt keine synchrone Rückfrage an die Quelle.

`source_events` liefert an die Prüfungsfunktion des Controllers. Diese prüft Quellen-ID, eine stabile von null verschiedene Epoch, strikt steigende gemeinsame Sequenzen und gültige Werte. `application_events` liefert akzeptierte nichtterminale Meldungen an die Anwendung. Ein terminaler Quellenstatus löst stattdessen den eigenen Abschlussweg aus.

Queues begrenzen die Anzahl wartender Nachrichten, nicht deren gesamte Byte-Größe. Standardkapazität ist 4096 je Kanal, das Zustellbudget beträgt 64 je Aufruf. Ausgelieferte Batches, Anwendungszustand und weitere Queued Connections hinter `events_ready` werden dadurch nicht begrenzt.

Ein nach dem Schließen noch gehaltener `shared_ptr<IBackendEventSink>` liefert bei weiteren Veröffentlichungen `false`. Ein geschlossener Kanal benutzt keinen bereits zerstörten QObject-Kontext. Eine Session muss ihre Datenquellen-Threads trotzdem beenden; Referenzzählung ersetzt keinen Join.

## Stop, Abschluss und Zerstörung

`BackendSessionController::stop()` ist ein asynchroner Auftrag. Er kann auch aus einem `events_ready`-Handler im Thread der Steuerung gestellt werden und darf mehrfach aufgerufen werden.

Im Session-Ausführungsthread geschieht anschließend:

1. Weitere Verarbeitung wird als abgeschlossen markiert.
2. `IBackendSession::stop()` beendet alle Datenquellen-Threads und wartet auf ihr Ende. Es darf nicht auf den Thread der Steuerung beziehungsweise den GUI-Thread warten.
3. Die Session wird zerstört.
4. Noch nicht geprüfte Quellennachrichten werden verworfen. Noch wartende Anwendungsnachrichten werden in den Abschlussbatch übernommen; bei vorausgegangener Überlast können bereits Daten verworfen worden sein.
5. Ein gesonderter Auftrag stellt terminalen Status und danach `finished()` im Thread der Steuerung zu.

Solange das Empfängerobjekt existiert, wird genau ein terminaler Abschluss zugestellt. Nach `finished()` folgt kein weiteres `events_ready` dieses Controllers. Ein Neustart braucht einen neuen Controller. Dessen Session-Ausführungsthread bleibt bis zur Zerstörung bestehen.

Der Destruktor schließt beide Kanäle und wartet synchron auf Session-Bereinigung und Thread-Ende. Dabei werden keine weiteren GUI-Events verarbeitet. `stop()` und Destruktoren eines Adapters müssen deshalb ohne GUI-Rückfragen und in begrenzter Zeit abschließen. Es gibt keinen sicheren erzwungenen Abbruch eines hängenden fremden Threads.

## Fehlergrenzen

Laden und Metadatenprüfung melden Fehler synchron. Fehler beim Erzeugen/Starten der Session, ungültige Quellennachrichten und Überlast führen zu `Failed` mit anschließendem `finished`. `publish()` lässt keine Exceptions in fremde Datenquellen-Threads entweichen. Ein `false` ist vom Adapter zu behandeln, unabhängig davon, ob es durch Schließen, Überlast oder einen Übergabefehler entsteht.

`stop()` der Session ist `noexcept`. Qt-Signalhandler der Anwendung dürfen selbst keine Exceptions entweichen lassen. Normaler Stop, terminaler Fehler und Objektzerstörung sind unterschiedliche Situationen; ein bereits zerstörter Empfänger bekommt keine Abschlussbenachrichtigung.

## Fachlicher Anwendungsthread und spätere Integration

`MotionApplication` und `MotionWorkspace` erzeugen keinen Thread. Der lokale Katalogimport ist synchron; in der Szenarioprobe laufen Import, Beobachtungsprojektion und Workspace im selben Anwendungsthread. Operationen und synchrone Änderungsbenachrichtigungen laufen im erzeugenden Anwendungsthread. Threadprüfung, Reentranzregeln und spätere GUI-Zustellung sind im [Fachvertrag](MOTION_CORE.md) erklärt.

SEN-Adapter lesen und kopieren Daten im erlaubten SEN-Kontext; Busobjekte bleiben dort. Spätere GUI-Befehle werden als eigene Werte eingereiht. Der technische Status-/Diagnosekanal wird kein universeller Fachdatenkanal.

Die optionale [SEN-Referenzprobe](SEN_INTEGRATION.md) benutzt einen eigenen Testworker zum Fortschalten virtueller SEN-Zeit. SEN-Callbacks bleiben im SEN-Ausführungskontext. Eigene MotionFeedEvent-Werte werden durch dieselbe typisierte Kanalmechanik im Qt-Anwendungsthread zugestellt. Der Loader bleibt bis nach Worker-Join erhalten. Der Kanal wird vor seinem QObject-Ziel geschlossen. Diese Testtaktung legt keine Threadzahl oder Produktionsausführung der späteren SE fest.

## Bewegungsdaten und stärkerer Abschluss seit 0.7.0

Seit 0.8.0 ergänzt [QT_PRESENTATION.md](QT_PRESENTATION.md) eine zweite Abschlussgrenze: Erst nach allen Kern-Callbacks wird MotionWorkspaceModel.finish angefordert. Sein eigenes finished bestätigt den letzten Qt-Modellstand. Die Präsentationssenke nimmt eigene Kopien aus dem Kernthread an, während Modellmethoden ausschließlich im Modellthread laufen. Sie erzeugt keinen weiteren Thread.

[MOTION_RUNTIME.md](MOTION_RUNTIME.md) erklärt den getrennten Bewegungskanal und die optionale Session-Fähigkeit. Der generische finished-Nachweis bestätigt gestoppte/gejointe Schreiber und zerstörte Session; der Session-Ausführungsthread bleibt bis zur Controller-Zerstörung bestehen. MotionSessionController übernimmt danach noch wartende Bewegungswerte, beendet offene Datenversorgungen und meldet erst dann sein eigenes finished. Bereits gemeldete Quellenenden werden nicht doppelt erzeugt. Nach diesem Signal folgen keine eigenen Daten-/Statussignale. Ein zerstörter Empfänger bekommt keine Abschlusszustellung. Normales Budget und abschließender Drain werden dort ausdrücklich unterschieden.

Die optionale QML-Anwendung ergänzt keinen eigenen Arbeitsthread. Software-Rendering und Qt-interne Threads sind vom fachlichen Zustellpfad getrennt. [QML_STUDIO.md](QML_STUDIO.md) und Sicht 28 erklären den asynchronen Fensterschluss bis zum finalen Modellstand.
