# Feldschemas und skalierbare Zustandsverarbeitung

Stand 0.6.0, 08.12.2026. Dieser Schritt reduziert die wiederholte Handarbeit bei neuen Zustandsfeldern. Er ergänzt weder SEN-Anbindung noch GUI. Die Quellen- und Präsentationsgrenze bleibt erhalten; die bisherigen 79 Bewegungsvertragsprüfungen gelten weiter.

Der [fachliche Arbeitsentwurf](DOMAIN_MODEL.md) ordnet diesen implementierten Prototyp ein. Neue Anwendungsfälle und ihre Regeln werden vor weiterer Generierung aus der Fachlichkeit abgeleitet. Die bisherigen Quellen-/Auswahlregeln sind dadurch keine allgemeine Produktpolitik.

Seit 0.6.0 liegen Fachwerte und Beobachtungsumschlag in getrennten Headern. Ein typisierter erzeugter Visitor trägt Standardfelder auch durch den Katalogadapter. Der vollständige Nachweis steht in [IMPLEMENTATION_STEPS.md](IMPLEMENTATION_STEPS.md). Für den aktuellen Stand alle SDK-Verbraucher gegen 0.8 neu bauen; fachliche Skalierungsregeln bleiben unverändert.

## Problem und Entscheidung

Der erste Bewegungsdatenkern enthielt bewusst ausgeschriebene DTOs, Validatoren, Projektion und Vergleiche. Diese Wiederholung lässt sich bei einigen hundert Feldern kaum zuverlässig von Hand pflegen. Außerdem projizierte jede Änderung die ganze registrierte Welt.

Wir verwenden jetzt kleine **eigene Fachschemas**, erzeugten normalen C++17-Code und zwei gemeinsame Bausteine: `ContributionStore` für die Quellenmechanik und `ProjectionEngine` für die Projektion. Es gibt keine ungeprüfte Laufzeit-Map mit Feldnamen. Ein Tippfehler in einem C++-Feldzugriff bleibt ein Compilerfehler.

Das Schema ist Teil unseres Anwendungskontrakts. Es wird nicht aus dem veränderlichen SEN-/Produkt-FOM zum verbindlichen Datenmodell der Anwendung übernommen. Die Übersetzung von Produktfeldern und Einheiten bleibt im jeweiligen Adapter. [ADR 0005](adr/0005-schema-scaling.md) beschreibt Alternativen und Folgen.

![Schema und gemeinsame Verarbeitung](architecture/diagrams/17_schema_scaling.svg)

## Was von Hand gepflegt wird

| Änderung | Von Hand zu pflegen | Gemeinsam oder erzeugt |
|---|---|---|
| Standardfeld einer bestehenden Zustandsfamilie | Quellenfeld, Typ, Einheit, Standardgrenzen; gewünschte Ansichtsauswahl; Adapterabbildung | DTO, Prüfung, Feldmetadaten, typisierte Projektion und Inhaltsvergleich |
| Neue Familie mit denselben Lebensdauer-/Auswahlregeln | Eigenes Schema und CMake-Quelllisteneintrag für die erzeugte Application-Datei | Eingangs-/Ansichtsports, dünne benannte Application-Klasse, Store-Alias, Standardmechanik |
| Fachlich neue Berechnung oder Regel | Bewusster eigener C++-Anwendungsfall mit fachlichen Tests | Nicht als freier C++-Ausdruck in JSON verstecken |
| Neuer Backend-/FOM-Stand | Adapterübersetzung und Adaptertests | Fach-/Präsentationsverträge nur ändern, wenn sich deren eigene Bedeutung ändert |

Die Gesamtmenge an kompiliertem Code verschwindet nicht. Sie wird systematisch erzeugt. Der Nutzen ist eine einzige gepflegte Felddefinition für Standardmechanik und weniger Stellen, die Entwickler synchron ändern müssen. Adaptersemantik, Fachregeln, Berechtigungen und aussagekräftige Tests bleiben Entwicklungsarbeit.

## Aufbau eines Schemas

`schemas/motion.json` definiert Quellenlesestand und davon getrennt die gewünschte Präsentationsansicht. Eine kleine Feldergänzung könnte so aussehen:

~~~json
{"name": "vertical_speed_mps", "type": "real", "unit": "m/s", "min": -100, "max": 100}
~~~

Die getrennte Abbildung in `view_fields` bestimmt, ob und unter welchem Namen das Feld sichtbar wird:

~~~json
{"name": "climb_rate_mps", "source": "vertical_speed_mps"}
~~~

Das ist eine einfache deklarative Feldabbildung. Abgeleitete Werte aus mehreren Feldern, Koordinatentransformationen, Zeitkohärenz und neue Auswahlpolitiken sind weiterhin eigene C++-Fachlogik. Der Generator behauptet dafür keine allgemeine Lösung.

Unterstützt werden `real` (endliches double), `boolean`, `integer` (int64), `text` (mit positiver maximaler Byte-Länge), `geo_position` und ausdrücklich aufgezählte Enums. Numerische Grenzen sind `min`, `max` oder `max_exclusive`. Einheiten sind Metadaten und Dokumentation; sie bewirken keine automatische Umrechnung und keine statische Einheitenprüfung. Textlängen sind Byte-Grenzen, keine Anzahl sichtbarer Zeichen und keine UTF-8-Validierung.

Alle Quellenfelder sind optional. Ein Lesestand bleibt vollständig: fehlend bedeutet Rücknahme dieses Quellenbeitrags. `false` und `0` sind vorhandene Werte. Enums werden gegen ihre deklarierten Werte geprüft. Sequenz, Lauf, Epoch und Bindungsgeneration werden von der gemeinsamen Quellenmechanik geprüft.

## Zweites ausführbares Beispiel

`schemas/vehicle_systems.json` enthält Lichter (bool), Fahrwerksstellung (Enum), Kraftstoffmasse (double), Rufzeichen (begrenzter Text) und Besatzungszahl (int64). Die Ansicht benennt drei Felder um und lässt Rufzeichen sowie Besatzungszahl weg. Die Prüfung umfasst auch die nicht dargestellten Quellenfelder.

Dieses Modell zeigt Wiederverwendung über gemischte Typen und eine unabhängige Ansicht. Es ist eine Testfamilie, kein verbindliches Produktmodell für alle Fahrzeuge. Bewegung, Fahrzeugsysteme und spätere Wetterdaten sollten als überschaubare Fachfamilien wachsen. Das 1.000-Felder-Modell unten ist eine Belastungs-Fixture; es empfiehlt keinen monolithischen Entitätstyp für alle Fachbereiche. Diskrete Funksprüche und Medien benötigen andere Lebenszyklen als ein aktueller Zustandslesestand.

## Erzeugen, prüfen und debuggen

Im Dev Container im Projektverzeichnis:

~~~bash
python3 scripts/generate_models.py
python3 scripts/generate_models.py --check
python3 scripts/quality.py format
bash scripts/build.sh
~~~

Der Generator braucht nur Python-Standardbibliothek und für die formatierte Projektausgabe clang-format gemäß unserer unveränderten Konfiguration. Er erzeugt sieben gewöhnliche C++-Dateien pro Familie. Diese werden versioniert und im Review mitgeprüft. Ein normaler Bibliotheksbuild benötigt keine Generierung; CMake kompiliert die vorhandenen Dateien. Die Feldadditions-/Skalierungstests erzeugen eigene Fixtures im Buildverzeichnis und brauchen deshalb Python.

`schemas/generated.json` bindet Eingabeschemas, Generator, Formatkonfiguration und Ausgabedateien über Prüfsummen zusammen. `--check` läuft als CTest `schema-consistency`. Er erkennt veraltete oder manuell veränderte Ausgaben, ohne clang-format zu benötigen. Erzeugte Dateien werden nicht von Hand angepasst; eine nötige Änderung wird im Schema, Generator oder gemeinsamen C++-Baustein vorgenommen. Nicht mehr benötigte Familien samt Ausgaben werden bewusst entfernt; der Generator löscht keine beliebigen Dateien.

Der Debugger sieht gewöhnliche Structs, optionale Werte und benannte Ports. Für Herkunft gilt seit 0.5: `PresentedValue<T>::origin` ist ein `shared_ptr<const ValueOrigin>`. Alle Felder derselben gewählten Beobachtung teilen diese unveränderliche Herkunft; die Ansicht besitzt sie auch nach Quellenwechsel oder Entfernung weiter. Der Inhaltsvergleich vergleicht Herkunftswerte und nicht Zeigeridentitäten.

## Ablauf eines Updates

1. Der Adapter übergibt einen vollständigen eigenen, typisierten Lesestand im vereinbarten Anwendungsthread.
2. Die gemeinsame Quellenmechanik prüft Kontext und generierte Feldregeln. Erst bei Annahme ersetzt sie den Beitrag der Bindung und meldet deren betroffene EntityId zurück.
3. Ein Index von EntityId auf Quellen-/Objektbindungen liefert nur die Kandidaten dieser Entität. Geliehene Referenzen bleiben auf die synchrone Projektion beschränkt und verlassen sie nicht.
4. Die erzeugte Projektion wählt je **Ansichtsfeld** nach der bisherigen Politik: verfügbare Quelle, Priorität, stabiler Schlüssel. Herkunft wird pro Kandidatenbeobachtung einmal angelegt und zwischen Feldern geteilt.
5. Nur eine inhaltlich geänderte Ansicht erhält die nächste Revision und wird als eigener Wert synchron gemeldet. Die Ansicht enthält keine Store-/SEN-Referenz. Seit 0.8 übernimmt sim::qt_presentation die gepufferte Qt-Zustellung mit erzeugten Feldbesuchern.

Ein Quellenverlust bearbeitet nur Entitäten mit tatsächlichen Beiträgen dieser Quelle. Ein Epochwechsel entfernt deren alte Bindungen aus dem Index; die neue Sitzung muss neu binden. Objektentfernung entfernt ihre Indexbindung und behält die Generation als Tombstone. Der Anwendungskern erzeugt weiterhin keinen Thread und keine zusätzliche Queue.

## Was jetzt skaliert und was noch kostet

Ein Einzelupdate projiziert eine Entität statt aller registrierten Entitäten. Für F Ansichtsfelder und C gebundene Kandidaten dieser Entität benötigt die Standardauswahl ungefähr F mal C Feldprüfungen zuzüglich Prüf-/Kopierarbeit am Payload und logarithmischer Indexzugriffe. Der Index vermeidet das Durchsuchen fremder Quellenobjekte. Bei Quellenverlust ist die Arbeit weiterhin proportional zu den betroffenen Entitäten; die Ermittlung dieser Menge durchsucht die Objekte der betroffenen Quelle.

Vollständige DTOs und Ansichten verursachen weiterhin Speicher- und Kopierkosten proportional zu ihrer Feldzahl. `snapshot()` kopiert ausdrücklich alle angeforderten aktuellen Ansichten; es gehört nicht in eine hochfrequente Update-Schleife. Neue Unterschiede einzelner Felder, Byte-Limits, zeitliches Coalescing und GUI-Frequenzbegrenzung sind mögliche spätere Maßnahmen nach Messungen des realen Fachfeeds. Tombstones wachsen innerhalb einer Sitzung. Dieser Schritt liefert keine unbegrenzte Skalierbarkeit und keine Echtzeitgarantie.

`statistics()` liefert im Anwendungsthread monotone Diagnosezähler: `entities_projected` zählt neu berechnete Entitäten, `contributions_read` die dabei betrachteten Bindungen einschließlich noch leerer Bindungen. Das ist kein Zeitprofil und keine öffentliche GUI-Datenschnittstelle.

## Nachweise und reproduzierbarer Vergleich

`schema-field-addition` ergänzt eine Kopie des Bewegungsschemas ausschließlich um Vertikalgeschwindigkeit und den anderen Ansichtsnamen. Das eigene Testprogramm wird gegen diesen erzeugten Vertrag gebaut. Es prüft Feldtransport und Bereichsprüfung, ohne Store oder Projektionsmotor zu ändern.

`field-contract` prüft die zweite Familie, die getrennte Ansicht, gemischte Typen, geteilte unveränderliche Herkunft und den Index. `schema-generator` prüft ungültige Schemas, Grenzen, wiederholbare Ausgabe und das Erhalten eigener Fachdateien.

`schema-scaling` erzeugt und kompiliert drei **verschiedene** Familien mit 10, 100 und 1.000 Feldern. Jede umfasst Zahlen, bool, Text, Enum und Position. Je Lauf werden 1.000 Entitäten und 2.000 Quellenbindungen registriert. Beide Beiträge der Zielentität sind mit allen Feldern befüllt. 100 Änderungen aktualisieren wieder alle Felder des priorisierten Beitrags. Zähler müssen genau 100 Projektionen und 200 betrachtete Bindungen ergeben; andere Entitäten dürfen keine Änderungsbenachrichtigung erhalten. Danach wird der Quellenfallback geprüft.

Im Release-Build ausführen:

~~~bash
cmake -S . -B build/core-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DSIM_BUILD_QT_BACKEND=OFF
cmake --build build/core-release
./build/core-release/bin/sim-scaling-tests
~~~

Die Ausgabe enthält Feldzahl, Entitäten, Bindungen, Updates, Mikrosekunden und Arbeitszähler. Die Zeit umfasst Feldbefüllung, Übergabe, Prüfung, Speicherung, Projektion, Vergleich und synchrone Testsenke; Registrierung, Erstbefüllung und Fallback liegen außerhalb der Messung. Es wird nur eine Entität aktiv aktualisiert. Der Lauf ist deshalb ein kontrollierter Vergleich des Projektionspfads und kein vollständiger SE-/GUI-Lasttest. Es gibt absichtlich keinen instabilen Zeitgrenzwert im Vertragstest. Messwerte und Umgebung stehen in [VALIDATION.md](../VALIDATION.md).

## Umstellung von 0.4 auf 0.5

Öffentliche Fachheader und benannte Motion-Methoden bleiben für die vorhandenen Aufrufer nutzbar. `MotionStore` ist nun ein Alias auf die gemeinsame Template-Implementierung statt einer separat kompilierten Klasse. `ObservationResult` und `GeoPosition` liegen gemeinsam in `sim::types`; die bisherigen Namen in `sim::entities` bleiben als Aliase erhalten. `ValueOrigin` wird unveränderlich geteilt statt als optionaler Wert gespeichert. Das ist eine C++-SDK-/ABI-Änderung: alle Kernverbraucher neu bauen und `find_package(SimBackend 0.8 CONFIG REQUIRED)` verwenden.

Qt-Plugin-IID und der technische Backend-Vertrag ändern sich nicht. Seit 0.7.0 verbindet [sim::motion_runtime](MOTION_RUNTIME.md) den typisierten Fachport mit regulären Backend-Sessions. Fachwerte und gemeinsamer Zustandskern bleiben dabei ohne Qt baubar.
