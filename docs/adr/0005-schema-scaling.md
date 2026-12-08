# ADR 0005 - Eigene Feldschemas und gemeinsame Zustandsmechanik

Datum: 07.12.2026. Status: im Prototyp 0.5.0 umgesetzt. Ergänzt [ADR 0004](0004-motion-core.md); technische Qt-Plugin- und Threadverträge bleiben unverändert.

[ADR 0006](0006-domain-driven-contracts.md) präzisiert die weitere Richtung: Fachmodell und Anwendungsfälle bestimmen die Verträge, anschließend unterstützt der Generator deren Standardmechanik.

## Kontext

Die erste Motion-Implementierung wiederholt Standardmechanik an mehreren Stellen pro Feld. Bei hunderten Feldern bedeutet das hohen Pflegeaufwand und leicht auseinanderlaufende Validatoren, DTOs und Projektionen. Ihre weltweite Neuprojektion nach jeder Änderung wächst zudem mit unbeteiligten Entitäten.

Die eigene Grenze gegen veränderliche SE-/FOM-Modelle darf durch Vereinfachung nicht verloren gehen. Junior-Entwickler sollen normale Typen debuggen können; eigene Geschäftsbedeutung muss im Review erkennbar bleiben.

## Entscheidung

Eigene kleine JSON-Schemas definieren Zustandsfelder, Standardgrenzen und ausdrücklich getrennte Ansichtsfelder. Ein begrenzter Python-Generator erzeugt normale C++17-Structs, Ports, Standardregeln, Projektion, Vergleich und dünne benannte Application-Klassen. Erzeugte Dateien werden formatiert, versioniert und durch Prüfsummen auf Konsistenz geprüft.

Die Quellen-/Bindungsmechanik steht einmal in `ContributionStore`. Die Anwendung verwendet eine gemeinsame `ProjectionEngine` mit erzeugtem typisiertem Schema. Ein Entity-Index und betroffene IDs begrenzen Einzelupdates auf die tatsächlich betroffene Entität. Unveränderliche Herkunft wird innerhalb einer Projektion je Kandidatenbeobachtung einmal gespeichert und zwischen gewählten Feldern geteilt.

Die bestehenden vollständigen Lesestände, Auswahlregeln, Revisionen und synchronen Threadverträge bleiben erhalten. Eine zweite Familie und kompilierte Feldadditions-/Skalierungsfixtures prüfen Wiederverwendung. Die Paketversion steigt wegen der SDK-Änderungen auf 0.5.0.

## Abgewogene Alternativen

| Alternative | Bewertung |
|---|---|
| Jedes Feld weiterhin vollständig von Hand durchreichen | Für kleine Referenzmodelle übersichtlich, bei vielen Feldern zu viele synchron zu pflegende Stellen. |
| Alle Felder als string/Variant-Map | Weniger DTO-Zeilen, aber Fehler erst zur Laufzeit und schwächere Fachverträge; für den Kern nicht gewählt. |
| Stark reflektierende Template-Makros überall | C++17 bietet keine eingebaute Feldreflexion; komplexere Fehlermeldungen und schwererer Einstieg. Kleine interne Templates bleiben auf gemeinsame Mechanik begrenzt. |
| Backend-FOM automatisch als eigenes Modell übernehmen | Würde Produktänderungen erneut durch die Anwendung tragen und die bewusst gezogene Grenze schwächen. |
| Vollständige Modellierungs-/Codegenerierungsplattform | Zu großer neuer Wartungsumfang; der Generator bleibt auf standardisierte Zustandsfelder beschränkt. |
| Feld-Deltas und reaktive Abhängigkeitsgraphen sofort ergänzen | Können später helfen, verändern aber Rücknahme-, Reihenfolge- und Kohärenzregeln; zunächst gezielte Indizes und Messungen. |

## Folgen und Grenzen

Ein Standardfeld wird im Schema deklariert und im Adapter fachlich abgebildet. Neue Familien verwenden dieselben Mechanismen, benötigen aber einen CMake-Quelllisteneintrag. Der Generator selbst ist zusätzliche Infrastruktur und muss wie Produktionscode überprüft werden. Neue Standardtypen und Regeln erhalten Generator- sowie echte C++-Vertragsprüfungen.

Eigene Aggregationsformeln, Zeitkohärenz, Aufträge und Berechtigungen werden weiterhin bewusst in C++ modelliert. JSON akzeptiert keine frei ausführbaren Ausdrücke. Ereignisse und Streams passen nicht automatisch in diesen Zustandsmechanismus. Überschaubare Familien verhindern ein globales 1.000-Felder-Sammelobjekt.

Weniger Handarbeit bedeutet nicht weniger kompilierten Code oder konstante Laufzeit. Feldprüfung, Feldauswahl, DTO-Kopien und Speicher wachsen weiterhin mit den betroffenen Feldern und Beiträgen. Die 10-/100-/1.000-Felder-Fixtures messen einen eingeschränkten synchronen Updatepfad; sie ersetzen keinen Nachweis des künftigen SEN-/GUI-Lastmodells.

[SCALING.md](../SCALING.md) beschreibt Ablauf, Autorenworkflow, Migration, Komplexität und reproduzierbare Prüfungen.
