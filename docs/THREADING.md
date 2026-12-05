# Thread-Vertrag und Shutdown

## Zuständigkeiten

| Kontext | Ausschließlich dort |
|---|---|
| Catalog-/Fassaden-Thread | PluginCatalog, Plugin-Wurzelobjekt, BackendRuntime-Aufrufe und deren Signale |
| Backend-QThread je Runtime | Session erzeugen, starten, stoppen, zerstören; Eingangsereignisse prüfen |
| Adaptereigene Producer | Fremde Daten empfangen, im erlaubten Kontext in eigene Werte kopieren, publish() |
| Späterer GUI-Thread | Qt-Präsentationsmodelle ändern und QML anbinden |

Catalog und Runtime haben denselben QObject-Owner-Thread. Ein Aufruf aus einem anderen Thread meldet BackendError. Zerstörung im falschen Thread ist ein Programmierfehler und beendet den Prozess. Ein späterer Aufrufer aus einem anderen Qt-Thread muss den Auftrag zunächst per Queued Connection in den Owner-Thread überführen.

Die reine Factory-create()-Methode ist eine ausdrücklich reentrante Ausnahme: Sie wird im Backend-Thread aufgerufen und verwendet keinen veränderlichen Zustand des QObject-Wurzelobjekts. Alle veränderlichen Backend-Zustände gehören einer Session.

## Zustellung

publish() ist die einzige Methode des Quellenvertrags, die aus Producer-Threads aufgerufen werden darf. Die Nachricht wird als Wert übernommen. Ein Mutex schützt die Queue, und ein Qt-Auftrag weckt den Empfänger. Die Datenverarbeitung selbst läuft außerhalb des Mutex.

Der Lock schützt auch das Einplanen gegen das Schließen der Mailbox. Ein nach dem Schließen noch gehaltener shared_ptr auf den Sink liefert false und verwendet keinen bereits zerstörten QObject-Kontext. Eine Session muss ihre Producer trotzdem ordnungsgemäß beenden; ein shared_ptr ersetzt den Join nicht.

Die Eingangs-Mailbox prüft gemeinsame monotone Sequenz, stabile nichtleere Epoch und Quellen-ID. Queues begrenzen die Anzahl wartender Nachrichten, nicht die Byte-Größe einzelner Strings. Größenlimits für fachliche Nachrichten gehören in deren spätere Verträge.

## Was bedeutet stop()?

BackendRuntime::stop() ist ein asynchroner Auftrag. Er kann auch aus einem events_ready-Handler im Owner-Thread gestellt werden. Er wartet nicht auf die Session und kann mehrfach angefordert werden.

Im Backend-Thread passiert anschließend:

1. Weitere Verarbeitung wird als abgeschlossen markiert.
2. IBackendSession::stop() stoppt und verbindet alle Producer. Es darf nicht auf den GUI-/Fassaden-Thread warten.
3. Die Session wird im Backend-Thread zerstört.
4. Noch nicht verarbeitete Eingangsnachrichten werden verworfen. Bereits an die Ausgangsqueue übergebene Meldungen werden vor dem Abschluss zugestellt. Dies ist ein Abbruch-/Stopvertrag für technische Diagnosen, kein verlustfreier Flush für künftige fachliche Feeds.
5. Ein abschließender eigener SourceStatus und anschließend finished() werden im Fassaden-Thread zugestellt.

Nach finished() folgt für diese Runtime kein weiteres events_ready. Die Runtime ist einmalig; ein Neustart braucht eine neue Runtime. Ihr QThread bleibt bis zur Runtime-Zerstörung als inaktiver Eventloop-Thread bestehen.

## Zerstörung und Fehler

Der Destruktor schließt beide Mailboxen, fordert die Session-Bereinigung im Backend-Thread an und verbindet danach den QThread. Dabei werden keine weiteren GUI-Events verarbeitet. Deshalb müssen Session-stop()/Destruktoren ohne GUI-Rückfragen und in begrenzter Zeit abschließen können. Ein hängendes fremdes Backend lässt sich nicht durch sicheres gewaltsames Thread-Beenden reparieren.

Fehler beim Bibliotheksladen/Metadatenprüfen werden synchron geworfen. Fehler bei create()/start(), fehlerhafte Quellennachrichten und Überlast führen zu einem terminalen Failed mit anschließendem finished(). Producer dürfen keine Exceptions über publish() erhalten. Qt-Signalhandler der Anwendung dürfen selbst keine Exceptions entweichen lassen.

Normales Stoppen, ein Fehler und Zerstörung sind unterschiedliche Situationen: finished() gehört zum normalen/asynchronen Abschluss. Ein bereits zerstörter Empfänger bekommt keine Abschlussbenachrichtigung.

## Spätere SEN-/GUI-Integration

Ein SEN-Callback muss Daten im von SEN erlaubten Kontext lesen und kopieren. Der Adapter darf keine Busobjekte zur späteren GUI-Verwendung herausreichen. Befehle aus der GUI werden als eigene Werte eingereiht; der SEN-Adapter führt den tatsächlichen SEN-Zugriff wiederum im erlaubten SEN-Kontext aus.

Der spätere Datenkern erhält eigene fachliche Werte. Der Präsentationsadapter übernimmt daraus aufbereitete Werte in GUI-Modelle. Der technische BackendEvent-Kanal wird nicht zum universellen QVariant-/String-Kanal für alle FOM-Daten erweitert.
