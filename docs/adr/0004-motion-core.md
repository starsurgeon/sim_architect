# ADR 0004 - Qt-freier Bewegungsdatenkern und feldweise Projektion

Datum: 07.12.2026. Status: im Prototyp 0.4.0 umgesetzt. Geltungsbereich ist der erste lesende Fachpfad; eine Framework-Freigabe steht aus.

Die Standardmechanik wurde mit [ADR 0005](0005-schema-scaling.md) in 0.5.0 vereinfacht; die hier beschriebenen Fachregeln gelten weiterhin.

## Kontext

Der technische Backend-Unterbau transportiert Quellenstatus und Diagnosen. Für eine größere Anwendung brauchen wir eigene Fachverträge, eine Quellenaggregation und einen unabhängigen Präsentationsvertrag. Die technische Variante soll nicht alle späteren Fachbereiche aufnehmen.

Der erste Schritt muss Mehrquellenverarbeitung und die Trennung von Quellenobjekt und Anzeigemodell tatsächlich zeigen. Die gewählten Regeln müssen testbar sein, ohne Qt, SEN oder laufende Infrastruktur vorauszusetzen.

## Entscheidung

`sim::entities` beschreibt typisierte Bewegungsbeobachtungen. `sim::state` speichert geprüfte Quellenbeiträge. `sim::application` ordnet eigene EntityIds zu und wählt Beiträge je Feld. `sim::presentation_api` beschreibt eigene Ansichten und Benachrichtigungen.

Die eigene Identität wird ausdrücklich zugeordnet. Epoch und Bindungsgeneration begrenzen die Gültigkeit einer technischen Objektbindung. Sequenz und Simulationszeit werden je Bindung geprüft. Fehlende optionale Felder sind Rücknahmen innerhalb eines vollständigen Quellenlesestands.

Die Testpolitik wählt Verfügbarkeit vor Priorität und verwendet bei Gleichstand einen stabilen Quellen-/Objektschlüssel. Eine Ansicht darf Felder mehrerer Quellen enthalten und zeigt deshalb Herkunft und Datenstatus je Feld.

Der Kern arbeitet synchron in einem geprüften Anwendungsthread. Er erzeugt keine zusätzlichen Threads. Seine synchrone Änderungssenke ist kein Backend-Callback und keine automatische GUI-Zustellung.

## Alternativen und Folgen

| Alternative | Bewertung |
|---|---|
| Alle Fachdaten in `BackendEvent` aufnehmen | Verworfen: zentraler Sammeltyp koppelt technische Infrastruktur an alle Fachmodule. |
| Quellenobjekte direkt als GUI-Modelle verwenden | Verworfen: verhindert unabhängige Aggregation und lässt Backend-Lebenszyklen in die GUI gelangen. |
| Neuester Zeitstempel gewinnt immer | Verworfen: Quellenautorität und Lauf-/Zeitdomänen sind dadurch nicht geklärt. |
| Ganze Entität aus nur einer Quelle auswählen | Für andere Produkte möglich; demonstriert hier nicht die benötigte feldweise Ergänzung. |
| Ein eigener Thread je neuer Bibliothek | Verworfen: Layergrenzen definieren keine Ausführungsgrenzen. |
| Vollständiger Framework-Ausbau in diesem Schritt | Verworfen: der kleine eigene Datenkern soll vor seiner Runtime-/GUI-Anbindung unabhängig geprüft werden. |

Die Kernbibliotheken sind mit `SIM_BUILD_QT_BACKEND=OFF` ohne Qt-Suche baubar. Die bestehenden Qt-Plugin-Interfaces bleiben unverändert. Die dynamische Fachport-Anbindung, Zustellkapazitäten und fachlichen Schreibaufträge werden separat konkretisiert.

Diese Referenzpolitik löst noch keine allgemeine Identitätskorrelation, maximale Datenalter, Zeitkohärenz aller Felder oder große Datenmengen. Der [Fachpfad-Leitfaden](../MOTION_CORE.md) benennt Regeln, Grenzen und das ausführbare Beispiel.
