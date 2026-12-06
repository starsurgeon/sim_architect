# ADR 0003 - Session-Steuerung, Ereigniskanäle und Threadrollen

Datum: 06.12.2026. Status: im Prototyp 0.3.0 umgesetzt; eine spätere teamübergreifende Framework-Freigabe ist damit nicht vorweggenommen.

## Kontext

Die bisherigen technischen Rollen waren für neue Leser schwer zuzuordnen. Insbesondere wurde die öffentliche Steuerung als eigener Thread verstanden. Der interne Nachrichtentransport besitzt einen Puffer, plant jedoch zusätzlich die Zustellung in einem festgelegten Thread. Sein Name soll beides deutlich machen.

Das Team soll Architekturregeln von zufälligen Implementierungsdetails unterscheiden können. Die Anzahl von Bibliotheken darf nicht als Mindestzahl von Threads verstanden werden.

## Entscheidung

Die öffentliche Klasse heißt `BackendSessionController`. Jede Instanz steuert genau eine `IBackendSession`. Sie lebt mit dem `PluginCatalog` im Thread der Backend-Steuerung, in der Probe im Hauptthread.

Der interne Transport heißt `QueuedEventChannel`. `source_events` verbindet Datenquelle und Session-Prüfung; `application_events` verbindet Prüfung und Anwendung. Ein Kanal besitzt ein Zustellziel, begrenzten Puffer und eingereihte Zustellung, aber keinen Thread.

Der vorhandene Ausführungsthread heißt Session-Ausführungsthread. Der zusätzliche Thread des Testadapters heißt Datenquellen-Thread. Die Threadzahl und das Laufzeitverhalten werden in diesem Schritt nicht geändert.

## Abgewogene Alternativen

| Alternative | Bewertung |
|---|---|
| `EventQueue` | Leicht verständlich, beschreibt aber nur den Puffer und lässt die automatische Zustellung unerwähnt. |
| `QueuedEventDispatcher` | Beschreibt die Zustellung, kann jedoch eine Verteilung an mehrere Empfänger erwarten lassen. |
| `QueuedEventChannel` | Beschreibt die gerichtete Übertragung samt Puffer, Veröffentlichung und Schließen. Gewählt. |
| Allgemeiner Runtime-Name für die öffentliche Klasse | Weiterhin für die technische Bibliothek passend; für ein Objekt mit genau einer Session weniger präzise. |
| Verpflichtender Thread je Bibliothek oder Plugin | Nicht gewählt. Fachliche Zuständigkeit ist kein Ausführungsmodell. |
| Nur Hauptthread und gemeinsamer Session-/Datenquellen-Thread | Möglich, wenn Empfang und Session-Steuerung dieselbe Eventloop kooperativ nutzen können. Noch nicht implementiert; für die Testquelle technisch möglich. |
| Hauptthread plus fremder Datenquellen-Thread, ohne Session-Ausführungsthread | Mit dem heutigen synchron wartenden Session-Stop ungünstig: Warten und Session-Bereinigung lägen im Hauptthread. Ein anderer Stop-Vertrag wäre nötig. |

## Warum der Prototyp drei Threads zeigt

Eine reale Datenquelle kann eigene Threads besitzen, die wir nicht kontrollieren. Die Testquelle demonstriert deshalb einen fremden Veröffentlichungs-Kontext. Der separate Session-Ausführungsthread kann parallel dazu Start, Prüfung und kooperativen Stop steuern.

Das ist eine konservative Integrationsgrundlage, keine Forderung nach drei Threads je Quelle. Für SEN wird der passende Empfangs- und Aufrufkontext noch konkret geprüft. Ein zusätzlicher Datenkern-Worker oder ein Worker-Pool ist keine automatische Folge dieser Entscheidung.

## Folgen

Die Umbenennung ändert öffentliche C++-Namen und Include-Pfade. Deshalb trägt der Stand die Version 0.3.0; Verbraucher müssen angepasst und neu gebaut werden. Es gibt keine alten Aliasnamen. Die Plugin-IID und die virtuellen Factory-/Session-Interfaces bleiben unverändert bei Version 1.

Die Zustellung bleibt begrenzt, asynchron und ohne öffentliche Poll-Schleife. Die Semantik von `publish`, Überlast, `finished` und synchroner Zerstörung bleibt unverändert. [WORKFLOWS.md](../WORKFLOWS.md) erklärt sie Schritt für Schritt; [MIGRATION-0.3.md](../MIGRATION-0.3.md) nennt die alten und neuen Bezeichnungen.
