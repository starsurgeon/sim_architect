# Abläufe: vom Plugin bis zum abgeschlossenen Ereigniskanal

Diese Beschreibung folgt dem technischen Backend-Unterbau seit 0.3.0. Sie ist der Einstieg für Entwickler, die den Ablauf mit dem Debugger nachvollziehen möchten. Begriffe sind im [Glossar](GLOSSARY.md), Ausführungsregeln in [THREADING.md](THREADING.md) definiert.

Der zusätzliche Qt-freie Fachpfad seit 0.4.0 ist in [MOTION_CORE.md](MOTION_CORE.md) beschrieben. Der seit 0.5.0 gemeinsame fachliche Updatepfad wird Schritt für Schritt in [SCALING.md](SCALING.md) erklärt. Die folgenden Schritte betreffen weiterhin die technische Qt-Probe.

## Der Ablauf in drei Sätzen

> Die Datenquelle veröffentlicht eigene Wertnachrichten über einen gepufferten Ereigniskanal. Der Session-Ausführungsthread prüft diese Nachrichten. Ein zweiter Ereigniskanal stellt die akzeptierten Nachrichten im Thread der Backend-Steuerung bereit.

`source_events` führt von der Datenquelle zur Session-Prüfung. `application_events` führt von der Prüfung zur Anwendung. Beide sind Instanzen von `QueuedEventChannel`; keiner der beiden Kanäle besitzt einen eigenen Thread.

![Ereignisse und Session-Abschluss](architecture/diagrams/14_qt_events.svg)

## 1. Anwendung und Steuerung erzeugen

Die Probe erzeugt zuerst `QCoreApplication`, dann `PluginCatalog` und `BackendSessionController` im Hauptthread. Damit ist der Hauptthread zugleich der Thread der Backend-Steuerung. Ein zusätzlicher Steuerungs-Thread wird nicht angelegt.

Der Konstruktor der Steuerung erzeugt bereits den `session_thread` und startet dessen Qt-Eventloop. Ein einfaches QObject namens `session_context` wird diesem Thread zugeordnet. Es ist das Zustellziel für Session-Aufträge und `source_events`. Die Session selbst existiert zu diesem Zeitpunkt noch nicht.

Der zweite Kanal `application_events` verwendet den Controller als Zustellziel. Seine Zustellfunktion läuft daher im Thread der Backend-Steuerung.

## 2. Metadaten prüfen und Plugin laden

`PluginCatalog::inspect()` liest eingebettete Metadaten, ohne die Factory zu instanziieren. Es prüft IID, Vertragsversion, ID und Backend-Art und liest Capabilities.

`BackendSessionController::start()` prüft im Thread der Steuerung, ob der Controller noch unbenutzt ist und die Konfiguration eine Quellen-ID enthält. Der Catalog lädt die Bibliothek, erhält das Qt-Wurzelobjekt und prüft das eigene `IBackendFactory`-Interface sowie dessen Descriptor.

Dieser Teil ist **synchron**. Fehler werden als `BackendError` geworfen. Auch Bibliotheksladen kann Zeit benötigen; unsere asynchrone Session-Steuerung macht diesen Ladeschritt nicht automatisch nebenläufig.

Nach erfolgreichem Laden hält der Controller die Bibliothek am Leben, speichert die Konfiguration und reiht `begin()` per `Qt::QueuedConnection` beim `session_context` ein. `start()` bestätigt damit noch keine betriebsbereite Datenquelle.

## 3. Session im richtigen Thread starten

Im Session-Ausführungsthread ruft `begin()` zunächst `factory->create(config)` auf. Die Factory erzeugt die Session in genau diesem Thread. Danach erhält `session->start(source_events)` eine gemeinsame Referenz auf die Ereignissenke.

Das Test-Backend erzeugt zusätzlich einen `std::thread` namens `source_thread_`. Dieser Datenquellen-Thread sendet zuerst `Ready` und anschließend Heartbeats. Ein realer Adapter könnte stattdessen eigene Empfangsthreads oder fremde Callbacks verwenden.

Factory- und Session-Startfehler nach dem Einreihen werden als terminaler `Failed`-Status gemeldet. Die GUI wartet weder synchron auf `Ready` noch auf ein späteres `finished`.

## 4. Eine Nachricht veröffentlichen

Die Quelle erzeugt eine eigene `SourceStatus`- oder `Diagnostic`-Nachricht. Enthaltene Strings und IDs gehören dem Wert; SEN-Referenzen dürfen diese Grenze nicht überqueren.

`IBackendEventSink::publish(event)` ruft die Kanalimplementierung auf. Unter einem kurzen Mutex-Schutz übernimmt diese den Wert in die begrenzte Queue. Falls noch keine Zustellung eingeplant ist, stellt sie einen Qt-Auftrag an das Zielobjekt ein. Sie ruft die Empfängerverarbeitung nicht direkt im Datenquellen-Thread auf.

Ein erfolgreiches `publish()` bedeutet **angenommen**, nicht bereits geprüft, verarbeitet oder dauerhaft gespeichert. Die Methode wartet nicht auf die Verarbeitung im Zielthread. Sie verwendet einen Mutex und ist deshalb weder lock-free noch eine harte Echtzeitgarantie. `false` bedeutet, dass die Übergabe nicht angenommen wurde; der Adapter muss darauf reagieren.

## 5. Prüfen und weitergeben

Sobald die Eventloop des Session-Ausführungsthreads den Auftrag ausführt, entnimmt `QueuedEventChannel::drain()` bis zu 64 Nachrichten. Die Zustellfunktion läuft außerhalb des Queue-Mutex und ruft `forward()` der Controller-Implementierung auf.

Erst `accept()` im Controller prüft Quellen-ID, eine stabile von null verschiedene Epoch, eine strikt steigende gemeinsame Sequenz und bekannte Status-/Diagnosewerte. Die Sequenz darf Lücken besitzen. Eine ungültige Nachricht beendet die Session mit `Failed`.

Akzeptierte nichtterminale Nachrichten werden über `application_events` erneut eingereiht. Seine Zustellfunktion löst im Thread der Steuerung `events_ready(batch)` aus. Die Probe wertet den Batch aus und schreibt auf die Konsole. Batch-Grenzen sind kein fachlicher Transaktionsvertrag.

Bei Restdaten plant ein Kanal einen weiteren Zustellauftrag ein. Es gibt keinen periodischen öffentlichen `poll()`-Aufruf. Die 64er-Grenze begrenzt Arbeit je Zustellung; sie ist keine zugesicherte Latenz.

## 6. Stoppen und Abschluss beobachten

Nach drei Heartbeats ruft die Probe `controller.stop()` auf. Der Aufruf reiht `finish()` im Session-Ausführungsthread ein und kehrt zurück. Mehrfaches Stoppen ist erlaubt; ein noch nie gestarteter Controller bleibt unbenutzt.

`finish()` markiert die Verarbeitung als abgeschlossen. Es ruft `session->stop()` auf; die Test-Session signalisiert ihrem Datenquellen-Thread das Ende und wartet mit `join()` auf ihn. Danach wird die Session im Session-Ausführungsthread zerstört.

Aus `source_events` noch nicht verarbeitete Nachrichten werden verworfen. Aus `application_events` noch wartende Nachrichten werden übernommen und zusammen mit einem eigenen terminalen Status über einen gesonderten Abschlussauftrag zur Steuerung geschickt. Schon vorher ausgegebene Batches bleiben ausgegeben.

Im Thread der Steuerung folgt zunächst der letzte `events_ready`-Batch einschließlich terminalem Status und danach `finished`. Der Empfänger muss bis dahin existieren; zerstört ein Handler den Controller bereits während des letzten Batches, wird kein `finished` mehr an diesem Objekt ausgelöst.

`finished` bestätigt die beendete Session und die beendeten Datenquellen-Threads. Der Session-Ausführungsthread selbst bleibt bis zur Controller-Zerstörung als wartende Eventloop bestehen. Für eine neue Session wird ein neuer Controller erzeugt.

## 7. Überlast und terminale Fehler

Jeder Kanal besitzt standardmäßig Platz für 4096 wartende Nachrichten. Ist seine Queue voll, verwirft der Kanal die wartenden Werte, markiert Überlast und schließt für weitere Veröffentlichungen. `publish()` liefert `false`. Je nach Kanal erkennt der Worker den Fehler direkt oder über einen eingereihten Auftrag.

Die Steuerung beendet die Session mit `Failed`. Der Abschlussauftrag nutzt einen eigenen Weg, sodass eine volle Datenqueue den terminalen Fehler nicht verschluckt. Der letzte Datensatz allein ist daher keine vollständige Historie aller veröffentlichten Nachrichten.

Das ist ein sichtbarer Abbruchvertrag für technische Status-/Diagnosemeldungen. Er garantiert weder verlustfreie Zustellung noch Persistenz. Der typisierte Bewegungsfeed besitzt seit 0.7.0 einen eigenen [Session- und Abschlussvertrag](MOTION_RUNTIME.md). Funksprüche und Befehlsresultate benötigen gesonderte Regeln.

## 8. Controller zerstören

Der Destruktor läuft im Thread der Steuerung. Er schließt beide Kanäle, fordert die Session-Bereinigung im Session-Ausführungsthread an und wartet synchron auf deren Abschluss. Anschließend beendet und verbindet er den `session_thread`. Dabei wird keine verschachtelte GUI-Eventloop betrieben.

Deshalb darf `IBackendSession::stop()` niemals auf einen Rückruf aus dem Thread der Steuerung warten. Sonst entstünde ein Deadlock. Auch darf eine dauerhaft blockierende Backend-Schleife nicht die Session-Eventloop besetzen. Ein nicht kooperierendes Backend kann diese Bereinigung blockieren; ein sicherer erzwungener Thread-Abbruch wird nicht angeboten.

Bei Zerstörung werden keine Abschlussbenachrichtigungen an einen bereits zerstörten Controller versprochen. Normaler asynchroner Stop und synchrone Bereinigung sind unterschiedliche Verträge.

## Mit dem Debugger nachvollziehen

| Haltepunkt | Erwarteter Kontext | Beobachtung |
|---|---|---|
| `BackendSessionController::start` | Thread der Steuerung | Plugin laden, `begin()` einreihen |
| `Impl::begin` | Session-Ausführungsthread | Session erzeugen und starten |
| Lambda in `TestSession::start` | Datenquellen-Thread | `publish()` mit eigenen Werten |
| `QueuedEventChannel::drain` | Thread des jeweiligen Zielobjekts | Beide Kanäle verwenden dieselbe Klasse |
| `Impl::accept` | Session-Ausführungsthread | Prüfung vor Weitergabe |
| Handler für `events_ready` | In der Probe: Hauptthread | Batch wird sichtbar |
| `Impl::finish` und `TestSession::stop` | Session-Ausführungsthread | Datenquellen-Thread beenden, Session zerstören |

Die Dateien heißen `BackendSessionController.cpp`, `QueuedEventChannel.hpp`, `TestBackend.cpp` und `tools/backend_probe/main.cpp`. [DEBUGGING.md](DEBUGGING.md) beschreibt die Qt-Pretty-Printer.
