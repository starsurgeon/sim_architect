# Migration von 0.2.2 auf 0.3.0

Diese Änderung vereinheitlicht die Benennung. Threadzahl, öffentliche Methoden und Signalnamen sowie Zustell-, Stop- und Fehlerverhalten bleiben erhalten. Die öffentliche Host-Klasse und ihre Include-Datei ändern sich; bestehende Verbraucher müssen angepasst und neu gebaut werden.

| Früher | Jetzt | Art der Änderung |
|---|---|---|
| `BackendRuntime` | `BackendSessionController` | Öffentlicher C++-Klassenname |
| `sim/qt_runtime/BackendRuntime.hpp` | `sim/qt_runtime/BackendSessionController.hpp` | Öffentlicher Include-Pfad |
| `BackendRuntime.cpp` | `BackendSessionController.cpp` | Implementierungsdatei und Werkzeugreferenzen |
| `Mailbox` / `Mailbox.hpp` | `QueuedEventChannel` / `QueuedEventChannel.hpp` | Interne Kanalimplementierung |
| `input` | `source_events` | Quellereignisse vor der Prüfung |
| `output` | `application_events` | Anwendungsereignisse nach der Prüfung |
| Fassade / Fassaden-Thread | Backend-Session-Steuerung / Thread der Backend-Steuerung | Rollenbezeichnung; kein zusätzlicher Thread |
| Backend-QThread | Session-Ausführungsthread | Eindeutige Aufgabe |
| Producer-Thread / `producer_` | Datenquellen-Thread / `source_thread_` | Rolle und Member im Testadapter |

## Verbraucher umstellen

Den neuen Header einbinden und den Klassennamen einschließlich Signalzeigern ändern. Objektvariablen heißen in Probe und Tests nun `controller`. Eigene Variablennamen können beibehalten werden.

Die Bibliothek und ihr Exportziel heißen weiterhin `sim::qt_runtime`. `PluginCatalog`, `IBackendFactory`, `IBackendSession`, `IBackendEventSink` sowie `start`, `stop`, `events_ready` und `finished` behalten ihre Namen.

Es gibt keine Kompatibilitätsaliases für die alten Host-Namen. Anwendung und Verbraucher neu konfigurieren und bauen; Installationen mit alten öffentlichen Headern bereinigen oder einen neuen Installationspräfix verwenden. `find_package(SimBackend 0.3 CONFIG REQUIRED)` wählt den neuen Minor-Vertrag.

Die Umbenennung verändert die Plugin-IID und `contractVersion = 1` nicht: Das virtuelle Plugin-Interface wurde nicht geändert. Die bereits erforderliche Compiler-/STL-/Qt-Kompatibilität gilt weiter.

## Dokumentation

[Glossar](GLOSSARY.md), [Ablauf](WORKFLOWS.md), [Thread-Vertrag](THREADING.md) und [ADR 0003](adr/0003-session-control-event-channels.md) verwenden die neuen Namen. Die Gegenüberstellung auf dieser Seite ist absichtlich die einzige aktive Quelle für frühere Begriffe.
