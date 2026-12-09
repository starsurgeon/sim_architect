# Gemeinsame Begriffe

Diese Begriffe werden in Code, Reviews, UML und Dokumentation einheitlich verwendet. Die Namen beschreiben Verantwortlichkeiten; aus einem Bausteinnamen folgt kein eigener Thread.

| Begriff | Bedeutung und Abgrenzung |
|---|---|
| Synthetic Environment / SE | Fremdverantwortete Umgebung, aus der wir Daten beziehen und an die wir Aufträge richten. Ein lokaler Client macht uns nicht zum Eigentümer der Simulation. |
| Datenquelle | Liefert Informationen, z.B. SE über SEN oder der lokale JSON-Szenariokatalog für Planung. |
| Backend-Adapter | Übersetzt eine konkrete Technologie in unsere eigenen Verträge. Hält SEN-/FOM-Strukturen hinter der Integrationsgrenze. |
| Produkt-/Mapping-Adapter | Übersetzt ein konkretes, ggf. veränderliches Produkt-/FOM-Modell in eigene Fachbegriffe. Im Zielbild getrennt von generischem Datenempfang. |
| `PluginCatalog` | Prüft Metadaten und verwaltet geladene Qt-Plugin-Bibliotheken. |
| `IBackendFactory` | Eigener C++-Vertrag zum Beschreiben des Plugins und Erzeugen einer Session. Das technische Qt-Wurzelobjekt implementiert ihn. |
| `IBackendSession` | Genau eine zustandsbehaftete Verbindung bzw. Nutzung einer Quelle. Ihr Lebenszyklus gehört in einen festgelegten Ausführungsthread. |
| `BackendSessionController` | Öffentliche Backend-Session-Steuerung in `sim::qt_runtime`. Steuert genau eine Session und stellt technische Ereignisse bereit. |
| Thread der Backend-Steuerung | QObject-Zuordnung des Controllers und Catalogs. In der Probe identisch mit dem Hauptthread. |
| Session-Ausführungsthread | Führt Session-Erzeugung, Start, Prüfung, Stop und Zerstörung aus. Im Code `session_thread`. |
| Datenquellen-Thread | Adaptereigener oder fremder Thread, aus dem Nachrichten eintreffen. Im Test-Plugin `source_thread_`. |
| `QueuedEventChannel` | Gerichteter, begrenzt gepufferter Ereigniskanal mit automatischer Zustellung im Thread seines Zielobjekts. Hat keinen eigenen Thread und genau ein Zustellziel. |
| `source_events` | Ereigniskanal von der Datenquelle zur Prüfungsfunktion im Session-Ausführungsthread. |
| `application_events` | Ereigniskanal von der Prüfung zur Anwendung im Thread der Backend-Steuerung. |
| Ereignissenke / `IBackendEventSink` | Qt-freie Veröffentlichungsschnittstelle. Die Quelle kennt diese Senke, nicht die interne Kanalimplementierung. |
| `BackendEvent` | Aktuell ausschließlich `SourceStatus` oder `Diagnostic`. Kein Sammeltyp für sämtliche späteren Fachdaten. |
| Batch | Mehrere gemeinsam zugestellte Nachrichten. Kein fachlicher Transaktionsabschluss. |
| Epoch / Sequenz | Von null verschiedene Kennung eines Quellenlaufs und dessen strikt steigende gemeinsame Nachrichtensequenz. Sequenzlücken sind erlaubt. |
| Datenkern | Qt-/SEN-freie Speicherung und Zusammenführung eigener Beiträge; für Bewegungsdaten seit 0.4.0 implementiert. |
| Präsentationsvertrag | Schnittstelle für eigene Ansichten und Benachrichtigungen; für Bewegungsdaten implementiert. Benutzerabsichten folgen später. |
| `MotionFeedEvent` | Eigene Meldungen für technische Quellen-/Objektlebensdauer und Bewegungsbeobachtung; nicht der technische Status-/Diagnosekanal. |
| `MotionObservation` | Vollständiger Bewegungslesestand einer Quellenbindung, mit eigener Sequenz und Simulationszeit. |
| `SourceObjectKey` | Quelle, Epoch, opake Objektkennung und Bindungsgeneration; ausdrücklich einer eigenen EntityId zugeordnet. |
| `EntityMotionView` | Eigenständige Ansicht mit Feldwerten, Herkunft, Datenstatus und lokaler Revision. |
| Fachmodell | Anwendungseigene Begriffe, Beziehungen und Regeln, aus den Anwendungsfällen abgeleitet. Der Arbeitsentwurf steht in [DOMAIN_MODEL.md](DOMAIN_MODEL.md). |
| Beobachtung und Planung | Beobachtung beschreibt einen gemeldeten Istzustand; Planung beschreibt eine vorgesehene Konfiguration. Beide besitzen eigene Rollen. |
| Bewegungsziel | Gewünschte Bewegungsgrößen, denen die SE folgen soll; getrennt vom beobachteten Zustand. |
| Direkte Zustandssetzung | Anforderung, benannte aktuelle Größen in der SE zu setzen; eigene Fähigkeit neben der Zielvorgabe. |
| Auftragsstand und Wirkungsnachweis | Kenntnis über Übergabe und Ausführung einerseits, gesonderte Beurteilung anhand geeigneter Beobachtungen andererseits. |
| Feldschema | Anwendungseigene deklarative Definition von Zustandsfeldern, Standardregeln und getrennten Ansichtsfeldern; keine Übernahme eines Produkt-FOM als Anwendungsmodell. |
| `ContributionStore` | Gemeinsame typisierte Quellen-/Bindungsverwaltung mit Index je eigener EntityId. |
| `ProjectionEngine` | Gemeinsame interne Verarbeitung betroffener Entitäten; verwendet erzeugte Feldprojektion und Inhaltsvergleich. |
| `sim::qt_runtime` | Technische Bibliothek für Qt-Integration. Der Bibliotheksname bezeichnet weder ein eigenes Backend noch eine zusätzliche Threadrolle. |

Frühere Bezeichnungen sind ausschließlich zur Umstellung in [MIGRATION-0.3.md](MIGRATION-0.3.md) aufgeführt.
