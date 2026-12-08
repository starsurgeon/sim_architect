# Bewegungsdatenkern: Verträge, Beiträge und Präsentationsansichten

Stand 0.5.0, 07.12.2026. Der seit 0.4.0 vorhandene Fachpfad beschreibt einen Qt-/SEN-freien Datenkern. Seit 0.5.0 entstehen Standardmechanik und Verträge aus eigenen [Feldschemas](SCALING.md); die folgenden fachlichen Regeln gelten weiterhin. Zwei deterministische Testquellen beliefern dieselbe Entität. Eine Konsolenprobe und Vertragstests prüfen die Zusammenführung.

Der [fachliche Arbeitsentwurf](DOMAIN_MODEL.md) ordnet diesen implementierten Prototyp ein. Neue Anwendungsfälle und ihre Regeln werden vor weiterer Generierung aus der Fachlichkeit abgeleitet. Die bisherigen Quellen-/Auswahlregeln sind dadurch keine allgemeine Produktpolitik.

## Was bereits zusammenspielt

`ScriptedMotionSource` liefert eigene `MotionObservation`-Werte über `IMotionObservationSink`. `MotionApplication` nimmt sie im Anwendungsthread entgegen. `MotionStore` prüft und speichert Beiträge je Quellenbindung. Die Anwendung wählt daraus je Feld einen Beitrag und stellt einen eigenen `EntityMotionView` bereit.

`IMotionViewReader` bietet kopierte Lesestände an. `IMotionViewSink` meldet vollständige geänderte Ansichten. Ein Empfänger erhält keine Referenz auf den Store und keine Backend-Session.

![Fachlicher Bewegungsdatenpfad](architecture/diagrams/16_motion_core.svg)

Die Probe `sim-motion-probe` verwendet diese Bibliotheken ohne Qt. Die vorhandene `sim-backend-probe` prüft weiterhin den technischen Qt-Plugin-/Threadpfad. Die Verbindung des fachlichen Ports mit der Qt-Backend-Runtime ist ein nachfolgender Integrationsschritt. Die technischen `BackendEvent`-Meldungen wurden um keine Fachdaten erweitert.

## Bibliotheken und erlaubte Abhängigkeiten

| Bibliothek | Verantwortung | Abhängigkeiten |
|---|---|---|
| `sim::types` | Eigene EntityId, Quellenobjektschlüssel und Simulationszeit | C++17 |
| `sim::entities` | Bewegungslesestand, Beobachtung und eigener Eingangsport | `sim::types` |
| `sim::state` | Quellenverfügbarkeit, Bindungen und geprüfte Bewegungsbeiträge | `sim::entities` |
| `sim::presentation_api` | Eigene Ansichten, Leseport und Änderungssenke | `sim::entities` |
| `sim::application` | Identitätszuordnung, Auswahlpolitik und Projektion | Fach-/Präsentationsverträge; Store und C++-Threadprüfung privat |

Die öffentliche Application-Datei enthält keine Store-Typen. Die Paketziele exportieren je Bibliothek nur deren öffentliche Include-Verzeichnisse. Eine reine Kernkonfiguration sucht keine Qt-SDK.

## Werte und Einheiten

| Feld | Vereinbarung |
|---|---|
| `position_wgs84` | Breite/Länge in Grad, Bereiche [-90, 90] und [-180, 180] |
| `altitude_msl_m` | Höhe in Metern über mittlerem Meeresspiegel; negative Werte sind erlaubt |
| `course_over_ground_deg` | Kurs über Grund, geografisch Nord = 0, Bereich [0, 360); kein Heading oder Magnetkurs |
| `ground_speed_mps` | Geschwindigkeit über Grund in m/s, nicht negativ |
| `observed_at` | Nichtnegative vergangene Millisekunden innerhalb einer ausdrücklich benannten Simulationslaufkennung |

Alle vorhandenen Zahlen müssen endlich sein. Der Adapter ist für die korrekte Einheiten-/Referenzumrechnung verantwortlich; der Kern interpretiert diese Konventionen und führt keine geodätischen Transformationen aus.

Ein `MotionState` ist ein **vollständiger Lesestand genau einer Bindung**. Ein fehlender optionaler Wert zieht deren früheren Feldbeitrag zurück. Er bedeutet weder Null noch unverändert. Ein vollständig leerer Lesestand ist erlaubt. Andere Quellen können weiterhin Werte liefern.

## Identität und Lebensdauer

`EntityId` ist die eigene fachliche Identität. Die Anwendung registriert sie ausdrücklich mit einem Anzeigenamen. Es gibt keine automatische Korrelation anhand von Namen, Quellenkennungen oder Listenpositionen.

`SourceObjectKey` enthält Quellen-ID, Epoch, opake Objektkennung und Bindungsgeneration. Mehrere solche Schlüssel dürfen derselben EntityId zugeordnet sein. Die Generation schützt gegen verspätete Daten nach Wiederverwendung einer Objektkennung.

`begin_source` registriert eine aktive Quelle. Eine höhere Epoch zieht ihre früheren Bindungen und Beiträge zurück. Die neue Sitzung muss Objekte erneut zuordnen. Ein wiederholter Start derselben noch aktiven Epoch ist idempotent; Wiederverbindung nach Quellenverlust benötigt eine höhere Epoch.

`disconnect_source` behält letzte Beiträge und markiert die Quelle als nicht verfügbar. `remove_object` zieht dagegen den Beitrag dieser Bindung zurück. Andere Beiträge und die eigene Entität bleiben erhalten. Ein Generationseintrag bleibt bis zum Sitzungswechsel als Tombstone gespeichert. Nach Entfernung kann dieselbe Objektkennung nur mit höherer Generation neu gebunden werden.

## Annahme und Reihenfolge

Eine Beobachtung benötigt eine bekannte aktive Quelle, aktuelle Epoch, bekannte aktive Objektbindung und passende Generation. Außerdem müssen Werte, Laufkennung und Zeitbezug passen.

Die Sequenz steigt strikt je (Quelle, Epoch, Objekt, Generation). Lücken sind erlaubt. Diese fachliche Sequenz ist von der gemeinsamen technischen Status-/Diagnosesequenz unabhängig. Zeitregression innerhalb derselben Bindung wird abgewiesen; gleiche Zeit bei steigender Sequenz ist erlaubt.

`ObservationResult` unterscheidet Annahme, ungültige Werte, fremden Lauf, unbekannte Quelle/Bindung, Quellenverlust, falsche Epoch/Generation, alte Sequenz und Zeitregression. Abgewiesene Nachrichten verändern weder Beitrag noch letzte angenommene Sequenz noch Ansichtsrevision. Fehlerhafte Konfiguration und falscher Aufrufkontext sind Programmierfehler und werden als C++-Exception gemeldet.

## Auswahl je Feld

Die Anwendung verwendet für jedes vorhandene Feld dieselbe explizite Reihenfolge:

1. Ein Beitrag einer verfügbaren Quelle gewinnt vor einem veralteten Beitrag.
2. Unter Beiträgen gleichen Verfügbarkeitsstatus gewinnt die höhere konfigurierte Priorität.
3. Bei Gleichstand entscheiden Quellen-ID und dann Objektkennung lexikografisch aufsteigend.

Die Empfangsreihenfolge und quellenübergreifende Zeitstempel entscheiden nicht. Diese Regel ist die gewählte Testpolitik, keine allgemeine fachliche Wahrheit für jedes Produkt. Altersschwellen, maximale Zeitabstände zusammengeführter Felder und Schreibzuständigkeiten sind noch nicht festgelegt.

Eine Ansicht kann Kurs und Geschwindigkeit aus Quelle A, Höhe aus Quelle B enthalten. Jedes Feld besitzt deshalb einen eigenen Datenstatus und optional eine unveränderlich geteilte Herkunft mit Beobachtungszeit. Die zusammengeführte Ansicht ist kein atomarer SE-Snapshot.

## Beispiel der Konsolenprobe

Die eigene Entität `entity-01` erhält Beiträge aus `live-test/object-17` mit Priorität 100 und `reference-test/record-42` mit Priorität 10.

Zunächst liefert die Referenzquelle Höhe 1200 m. Die andere Quelle ergänzt Kurs 90 Grad und Geschwindigkeit 200 m/s. Eine einzige Ansicht enthält damit Werte aus zwei Quellen.

Ein weiterer Live-Lesestand liefert auch Höhe 1500 m und gewinnt damit die Höhenauswahl. Nach Live-Quellenverlust wird die weiterhin verfügbare Referenzhöhe 1200 m gewählt; Kurs und Geschwindigkeit bleiben als veraltet erhalten. Die bestätigte Entfernung der Live-Bindung zieht diese beiden Werte zurück. Die Entität und die Referenzhöhe bleiben sichtbar.

Beide Quellen sind skriptgesteuerte Testquellen. Es handelt sich noch nicht um den lokalen Szenariokatalog oder einen realen SEN-Adapter.

## Präsentationsvertrag und Threadkontext

`EntityMotionView` ist ein eigener, kopierbarer Lesestand mit EntityId, Anzeigename und lokaler Revision. Die erste Ansicht hat Revision 1. Sichtbare Änderungen an Wert, Herkunft, Datenstatus oder Beobachtungszeit erhöhen sie und lösen `on_motion_view` aus. Ein nur intern fortgeschrittener Sequenzzähler erzeugt keine unveränderte Ansicht erneut.

`Available` bedeutet: Die gewählte Quelle ist verfügbar und besitzt einen gültigen Feldbeitrag. Es ist keine Garantie für ein maximales Datenalter. `Stale` kennzeichnet einen erhaltenen Wert einer getrennten Quelle. `Unavailable` besitzt weder Wert noch Herkunft.

Die Anwendung besitzt keinen eigenen Thread. Alle fachlichen Operationen einschließlich `snapshot()` laufen im erzeugenden Anwendungsthread und werden dort geprüft. Die Zerstörung setzt voraus, dass keine weiteren Aufrufer aktiv sind. Benachrichtigungen sind synchron im selben Thread; vor dem Callback sind die Ansichten aktualisiert. Der Handler darf lesen, aber keine reentranten Änderungen auslösen. Er ist `noexcept` und darf keine Exceptions entweichen lassen. Eine langsame Senke blockiert diesen Anwendungsthread; Transport und Backpressure werden bei der späteren Runtime-/GUI-Anbindung ergänzt.

Die feste Senke wird bei Konstruktion als `shared_ptr` übernommen. Es gibt noch keine dynamischen Abonnements. Anwendung und Senke dürfen sich nicht gegenseitig besitzend referenzieren. Ein späterer Qt-Adapter muss eigene Ansichten gepuffert in den GUI-Thread überführen; Queued Connections entstehen durch diese Interfaces nicht automatisch.

## Bauen und nachvollziehen

Im bisherigen Qt-Dev-Container:

~~~bash
bash scripts/build.sh
./build/gcc12-debug/bin/sim-motion-probe
~~~

Eigenständiger Kernbuild ohne Qt-SDK:

~~~bash
cmake -S . -B build/core-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIM_BUILD_QT_BACKEND=OFF
cmake --build build/core-debug
ctest --test-dir build/core-debug --output-on-failure
./build/core-debug/bin/sim-motion-probe
~~~

Die normalen Qt-Presets bleiben verfügbar. Der Kernexport kann mit `find_package(SimBackend 0.5 CONFIG REQUIRED)` und `sim::application` konsumiert werden. Bei einer Kerninstallation ohne Qt bleiben die Qt-Targets ausgeschlossen.

## Grenzen und nächste Integration

Dieser Schritt liefert aktuelle Bewegungsansichten und synchrone Änderungsbenachrichtigungen. Persistenz, Ereignisreplay, Laufwechsel im bestehenden Application-Objekt, Entity-Löschung und eine GUI-Befehlsseite gehören zu späteren Schritten. Für einen neuen Simulationslauf wird ein neuer Anwendungskern erzeugt.

Seit 0.5.0 projiziert ein Einzelupdate nur die betroffene Entität und liest über einen Index deren Quellenbindungen. Quellenverlust und Epochwechsel betreffen die Entitäten mit tatsächlichen Beiträgen der Quelle. [SCALING.md](SCALING.md) beschreibt den gemeinsamen Store, die Projektionsmechanik und die 10-/100-/1.000-Felder-Prüfungen. Vollständige Lesestände und Ansichten verursachen weiterhin feldzahlabhängige Kosten. Kapazitäts-/Byte-Limits und Backpressure des Fachfeeds werden bei seiner Runtime-Anbindung konkretisiert. Tombstones wachsen innerhalb einer Sitzung mit den gesehenen Objektkennungen.

Der nächste Integrationsschritt verbindet den typisierten Bewegungsport mit der Backend-Ausführung und dem gepufferten Transport. Danach kann der Qt-Präsentationsadapter die vorhandenen Ansichten konsumieren. Fachliche Steueraufträge bekommen eigene Absichts-/Ergebnisverträge; sie werden nicht als beobachtete Bewegungswerte ausgegeben.
