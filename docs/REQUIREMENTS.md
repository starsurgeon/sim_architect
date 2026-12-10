# Anforderungen, Entscheidungen und Nachweise

Die Anforderungen leiten das Design. Die Tabelle unterscheidet implementierte technische Regeln von fachlichen Zielen, die erst in späteren Schritten nachgewiesen werden. Sie stellt keine Framework-Freigabe dar.

| ID | Anforderung und Grund | Entscheidung / Konsequenz | Stand und Nachweis |
|---|---|---|---|
| A-01 | Änderungen an SEN-/NETN-/Produktmodellen sollen den Anwendungskern nicht destabilisieren. | Eigene Werte und Ports; fremde Typen bleiben im Adapter. | Technische Verträge und Bewegungsdatenkern ohne Qt/SEN baubar und durch `architecture` geprüft. Echte FOM-Abbildung noch offen. |
| A-02 | Weitere Backends und Quellen sollen ohne GUI-Umbau integrierbar sein. | Factory-/Session-Vertrag, dynamisches Laden, optionale Fachports. | Reguläres Qt-Testbackend mit Bewegungsport tatsächlich geladen. Lokaler JSON-Katalog als unabhängige Planungsquelle implementiert. |
| A-03 | GUI-Reaktionsfähigkeit und Datenkonsistenz dürfen nicht von fremden Callback-Kontexten abhängen. | Eigene Werte, expliziter Zustellthread, Session-Lebenszyklus außerhalb der GUI. | Thread-Zustellung und falsche Aufrufer geprüft. Laden und Destruktor warten weiterhin synchron; keine Echtzeitgarantie. |
| A-04 | Mehrere Quellen können eine Ansicht beliefern; Quellobjekt und Anzeigeobjekt sind nicht identisch. | Eigener Datenkern mit Korrelation, Aggregation und Präsentationsvertrag. | Explizite Zuordnung und feldweise Projektion aus zwei Testquellen. Typisierter Session-Transport seit 0.7.0 geprüft; allgemeine Korrelation bleibt offen. |
| A-05 | Langsame Empfänger dürfen keinen unbegrenzten Rückstau erzeugen. | Begrenzter `QueuedEventChannel`, Zustellbudget, sichtbarer Abbruch bei Überlast. | Kapazitäts-/Langsamempfängertests bestanden. Byte-Limits und fachliche Coalescing-Regeln noch offen. |
| A-06 | Plugin-, Session- und Callback-Lebensdauer müssen eindeutig sein. | Eine Session je Controller, Stop vor Zerstörung, Bibliotheksreferenz bis nach Join, eigener Abschlussweg. | Mehrfacher Stop, aktive Zerstörung und parallele Sessions geprüft. Motion-Runtime: Restdaten und Quellenenden vor finished; kein eigenes Signal danach. |
| A-07 | Fehler und veraltete oder fremde Quellennachrichten müssen sichtbar sein. | Prüfung von ID/Epoch/Sequenz/Werten; synchrone Ladefehler und asynchrone Sessionfehler getrennt. | Fehler-Fixtures, Startfehler, falsche Quelle und monotone Ausgabe geprüft. Nicht jede ungültige Feldkombination besitzt bisher einen eigenen Testfall. |
| A-08 | Integration soll typisiert und ohne öffentliche Poll-Steuerung funktionieren. | Eigene C++-Interfaces plus Qt-Plugin-Mechanismus; ereignisgesteuerte Zustellung. | `backend-contract`, `backend-probe` und `architecture`. Kompatible C++-/Qt-Toolchain bleibt Voraussetzung. |
| A-09 | Ein Team ab 15 Personen und weitere Teams müssen Zuständigkeiten nachvollziehen können. | Glossar, Ablaufbeschreibung, ADRs, getrennte Implementierungs-/Zielsichten und reproduzierbare Exporte. | Dokumentationspaket einschließlich Portbindung und Abschlussreihenfolge aus 0.7.0. Verständlichkeit und Freigabe mit den Teams prüfen. |
| A-10 | Hunderte Felder dürfen keine vielfach wiederholte Standardmechanik pro Feld erfordern. | Eigene Schemas, erzeugte C++17-Verträge, gemeinsamer Store und Projektionsmotor, betroffene IDs und Entity-Index. | Zweite gemischte Familie, kompilierte Feldaddition und 10-/100-/1.000-Felder-Fixtures; Grenzen in [SCALING.md](SCALING.md). |
| A-11 | Eigene Fachbegriffe und Anwendungsfälle sollen die Verträge bestimmen. | Fachmodell vor Schema-, Adapter- und GUI-Abbildung; Entscheidung ADR 0006. | Arbeitsentwurf in [DOMAIN_MODEL.md](DOMAIN_MODEL.md) und [USE_CASES.md](USE_CASES.md); neue Fälle noch nicht implementiert. |
| A-12 | Beobachtungen, Katalogplanung und Benutzerabsichten müssen unterscheidbar bleiben. | Getrennte Informationsrollen und passende Auswahlregeln; kein Katalog-Anfangswert als Live-Ersatz. | B-01/B-02 durch workspace-contract und echte JSON-Katalogprobe nachgewiesen; bestehende generische Fallback-Tests behalten ihren eigenen Umfang. |
| A-13 | Zielvorgabe und direkte Zustandssetzung werden beide benötigt. | Getrennte Operationen und Fähigkeiten; Auftrag, gemeldete Ausführung und Wirkung getrennt verfolgen. | Vom Benutzer bestätigt; Größen des Prototyps vereinbart: Kurs/Geschwindigkeit über Grund und Höhe über MSL; Produktfähigkeiten und Ergebnisnachweise noch zu klären. |
| A-14 | Qt soll ausschließlich eigene Fachansichten konsumieren; neue Standardfelder sollen bis zur Anzeige durchlaufen. | sim::qt_presentation ohne Application-/Backend-Abhängigkeit, erzeugte Feldbesucher und eigener Modellabschluss. | Qt-Modellvertrag, End-to-End-Probe und schema-qt-field-addition; lesende QML-Anwendung mit generischer Feldertabelle seit 0.9.0. |
| A-15 | Die Oberfläche muss Planung von Beobachtung unterscheiden und beim Schließen geordnet abschließen. | Getrennte Anzeigen, explizite Veraltet-/Fehlerzustände, Session-Abschluss vor Modellabschluss und Anwendungsende. | qml-normal, qml-close und qml-failure prüfen die echte QML-Anwendung. Tatsächlich ausgeführte Umgebungen stehen in VALIDATION.md. |

## Bewusste Grenzen

Der aktuelle Kanal garantiert weder verlustfreie Historie noch Exactly-once-Verarbeitung, Persistenz oder eine feste Latenz. Ein erfolgreiches `publish()` ist eine Übergabebestätigung. Der technische Statuspfad verwirft beim Stop noch nicht geprüfte Quellennachrichten. Die [Motion-Runtime](MOTION_RUNTIME.md) liefert ihren verbleibenden Bewegungspuffer vor finished aus. Überlast verwirft Puffer und endet sichtbar mit Failed.

Zustandsdaten, diskrete Ereignisse und Streams dürfen deshalb später unterschiedliche Transport- und Wiederanlaufregeln besitzen. Ein Kursauftrag benötigt zudem Berechtigung, Korrelation und Ergebnissemantik. Diese Verträge werden nicht aus den heutigen Status-/Diagnosemeldungen abgeleitet.

## Prüfnachweise lesen

[VALIDATION.md](../VALIDATION.md) enthält die tatsächlich ausgeführten Prüfungen und die nicht getesteten Umgebungen. Ein bestandener Vertragstest ist ein Nachweis für seine Szenarien; er ist kein allgemeiner Beweis für Race-Freiheit, alle SEN-Kontexte oder unbegrenzte Skalierbarkeit.

[REVIEW.md](REVIEW.md) dient als kompakter Prüfpfad für Änderungen. Entscheidungen mit Alternativen und Folgen stehen in den [ADRs](adr/0003-session-control-event-channels.md).
