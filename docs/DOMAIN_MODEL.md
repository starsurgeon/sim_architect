# Fachmodell und fachliche Verantwortlichkeiten

Stand 08.12.2026. **Fachlicher Arbeitsentwurf** über der in 0.6.0 erweiterten technischen Grundlage. Der Benutzer hat zwei getrennte Bewegungsaktionen bestätigt: Zielwerte anfordern und den aktuellen Zustand direkt setzen. Die folgenden Vertragsregeln sind Entwurfsvorschläge für die gemeinsame fachliche Prüfung. B-01/B-02 aus [USE_CASES.md](USE_CASES.md) sind in 0.6.0 implementiert und geprüft; weitere Abläufe bleiben Entwurf. Der aktuelle Codezuschnitt steht in [IMPLEMENTATION_STEPS.md](IMPLEMENTATION_STEPS.md).

## Zweck und fachliche Grenze

Die Anwendung unterstützt das Beobachten und Steuern einer fremdverantworteten Synthetic Environment. Sie bildet die für diese Aufgaben benötigten Begriffe, Regeln und Aufträge ab. Mehrere SEN-Busse, Produkt-FOMs und weitere Quellen werden darauf abgebildet. Die SE entscheidet über ihre tatsächlichen Objekte und die Ausführung externer Aufträge.

Die Modellierung beginnt bei Anwendungsfällen und fachlicher Bedeutung. Daraus entstehen eigene Verträge und anschließend deren technische Umsetzung. Der Datenfluss kann weiterhin bei einer Quelle beginnen. Ein Feld im SEN-Modell begründet für sich allein noch keinen Begriff, keine Steuerfunktion und keine Auswahlregel unserer Anwendung.

![Fachliche Ableitung und technische Umsetzung](architecture/diagrams/18_domain_design.svg)

## Fachliche Bereiche

| Bereich | Verantwortung im Entwurf |
|---|---|
| Entitäten | Eigene Identität, Art des Objekts, Existenzwissen, beobachtete Eigenschaften und anwendbare Fähigkeiten |
| Steuerung | Benutzerabsichten prüfen, eine zuständige Ausführungsstelle bestimmen, Aufträge und Ergebnisse verfolgen |
| Szenariokatalog | Versionierte Vorlagen, geplante Anfangswerte und unterstützte Konfigurationen bereitstellen |
| Umwelt | Spätere Wetter- und Umgebungsbeobachtungen mit eigener räumlicher und zeitlicher Gültigkeit |
| Kommunikation | Spätere Funksprüche und Kanalzustände; einzelne Nachrichten haben andere Lebenszyklen als aktuelle Zustandswerte |

Flugzeuge, Fahrzeuge und Schiffe können gemeinsame Bewegungswerte besitzen, aber unterschiedliche Steuerfunktionen. Fahrwerk, Cargo-Türen und Lichter werden als fachliche Fähigkeiten beziehungsweise Zustandsgruppen entworfen. Ein globaler Entitätstyp mit allen möglichen Feldern würde diese Unterschiede verdecken. Eine Fähigkeitsprüfung muss zudem zwischen grundsätzlich anwendbar, vom Backend unterstützt und aktuell ausführbar unterscheiden.

## Begriffe für die ersten Anwendungsfälle

Die folgenden Namen sind fachliche Arbeitsbegriffe. Sie legen noch keine neuen C++-Klassen oder Bibliotheksziele fest.

| Begriff | Bedeutung und Verantwortung |
|---|---|
| EntityRef | Eigene Objektidentität im Kontext eines Simulationslaufs. Quellenobjektkennungen werden ausdrücklich zugeordnet. Ein Anzeigename ist kein Identitätsschlüssel. |
| Quellenbindung | Technische Zuordnung eines Quellenobjekts zu einer EntityRef. Mehrere Bindungen dürfen dieselbe Entität beliefern. Epoch und Bindungsgeneration gehören hierher. |
| Beobachteter Bewegungszustand | Aussage einer Quelle über einen Zustand mit ausdrücklich benannten Größen und Zeitbezug. Er kann unvollständig, veraltet oder nicht mehr versorgt sein. |
| Bewegungsziel | Gewünschte Bewegungsgrößen, denen die SE folgen soll. Zielsetzung und beobachtete Bewegung werden getrennt geführt. |
| Direkte Zustandssetzung | Anforderung, benannte aktuelle Zustandsgrößen in der SE zu setzen. Die tatsächliche Übernahme muss gesondert bestätigt oder beobachtet werden. |
| Steuerfähigkeit | Fachlich beschriebene Operation mit unterstützten Größen, Einschränkungen und Ergebnisnachweisen. Sichtbarkeit eines Werts beweist keine Schreibfähigkeit. |
| Steuerzuständigkeit | Festlegung, welches Backend ein bestimmtes Objekt für eine bestimmte Operation steuern darf. Lesende Quellenpriorität und Schreibzuständigkeit sind unabhängig. |
| Auftragskennung | Eigene Korrelation einer konkreten Ausführungsanforderung, einschließlich Simulationslauf und Zielkontext. Sie ist keine Nachrichtensequenz. |
| Auftragsstand | Wissen über Übergabe, Annahme, Ablehnung oder gemeldete Ausführung. Ein unbekannter Ausgang bleibt als solcher sichtbar. |
| Wirkungsnachweis | Gesonderte Feststellung anhand geeigneter neuer Beobachtungen. Ein ähnlicher Messwert allein beweist keinen kausalen Zusammenhang mit dem Auftrag. |
| Szenariovorlage | Eigene, versionierte Beschreibung einer gewünschten Anfangskonfiguration. Eine Vorlage ist kein Nachweis eines laufenden SE-Objekts. |

## Drei unabhängige Sichten auf ein Objekt

Existenzwissen, Datenversorgung und Steuerfähigkeit werden getrennt geführt. Eine bekannte Entität kann nach Verbindungsverlust weiterhin existieren, während ihre letzten Bewegungswerte veraltet sind und neue Aufträge derzeit nicht ausführbar sind.

Ein Create-Auftrag kann mit einer vorgemerkten eigenen Identität verbunden sein. Die GUI zeigt dann den Erzeugungsauftrag beziehungsweise einen ausdrücklich gekennzeichneten Platzhalter. Erst ein geeigneter Nachweis bestätigt die Existenz in der SE. Ein erfolgreicher lokaler Methodenaufruf reicht dafür nicht.

Die Entfernung einer Quellenbindung zieht deren Beiträge zurück. Sie beweist nicht automatisch die Entfernung der fachlichen Entität: weitere Busse können sie weiterhin beschreiben. Eine bestätigte SE-Entfernung benötigt eine dafür zuständige Lebensdaueraussage. Bei einem neuen Simulationslauf werden Aufträge und Beobachtungen des alten Laufs nicht auf neue Objekte übertragen.

## Beobachtung, Planung und gewünschte Wirkung

| Information | Beispiel | Zulässige Aussage |
|---|---|---|
| Beobachtung | Live-Quelle meldet Höhe 1.500 m MSL | Diese Quelle hat diesen Wert zu diesem Zeitbezug beobachtet. |
| Katalogvorgabe | Vorlage enthält Anfangshöhe 1.200 m MSL | Dieser Wert ist für eine Anfangskonfiguration vorgesehen. |
| Bewegungsziel | Benutzer fordert Höhe 2.000 m MSL an | Diese Höhe wird gewünscht; ihr Erreichen ist noch offen. |
| Auftragsmeldung | Backend meldet Zielsetzung übernommen | Das Backend bestätigt die vereinbarte Operation; die Höhe kann noch unverändert sein. |

Eine Katalogvorgabe darf nach Ausfall der Live-Quelle nicht als aktueller Ersatzwert erscheinen. Im Beispiel bleibt die letzte Beobachtung 1.500 m als veraltet sichtbar; die geplanten 1.200 m können daneben als Planung angezeigt werden. Die generische Mehrquellenauswahl des Prototyps zeigt Wiederverwendung, begründet aber keine solche fachliche Ersetzbarkeit.

Der Katalog kann zusätzlich beschreibende Metadaten liefern, für die er fachlich maßgeblich ist. Diese Rolle wird je Information vereinbart. Entscheidend ist deren Bedeutung, nicht allein die technische Herkunft aus einer Datei oder einem Bus.

Das gilt auch für zwei echte Beobachtungsquellen: Auswahl, Alter, Zeitdomäne und Autorität müssen zur Bedeutung der betreffenden Zustandsgruppe passen. Kurs und Geschwindigkeit können zusammen einen Bewegungsvektor beschreiben; eine feldweise Mischung beliebiger Quellen oder Zeitpunkte ist dafür erst nach einer fachlichen Kohärenzregel zulässig. Die bestehende lexikografische Entscheidung bei gleicher Priorität bleibt eine Beispielpolitik.

## Bedeutung von Bewegungsgrößen

Ein Vertrag benennt Größen eindeutig, etwa Kurs über Grund oder Heading, Geschwindigkeit über Grund oder eine ausdrücklich bestimmte Luftgeschwindigkeit, Höhe über MSL oder eine andere ausdrücklich bestimmte Höhenreferenz. Einheit und Bezugsrahmen gehören zur Bedeutung. Einheitenmetadaten im Generator erzwingen diese Semantik noch nicht.

Das vorhandene Lesebeispiel verwendet Kurs über Grund, Geschwindigkeit über Grund und Höhe über MSL. Ob dieselben Größen für beide Steueraktionen passen, ist fachlich noch festzulegen. Ein Adapter darf eine nicht unterstützte Bedeutung nicht stillschweigend durch ein ähnlich benanntes Produktfeld ersetzen. Er darf umrechnen, wenn die Voraussetzungen und die fachlich vereinbarte Abbildung erfüllt sind.

## Verträge an den Grenzen

**Eingangsverträge** transportieren eigene Beobachtungen samt technischem Quellenkontext. Produkt-/FOM-Objekte bleiben im Adapter. Das Fachmodell benötigt die relevante Bedeutung und Herkunft; Epoch, technische Bindungsgeneration und Empfangssequenz bestimmen die Gültigkeit der Quellenbindung.

**Anwendungsfälle** prüfen Identität, Kontext, unterstützte Operation, Zuständigkeit und fachliche Regeln. Sie verwenden ausdrücklich benannte Eingangs- und Ausgangsports. Ein Port drückt einen benötigten fachlichen Dienst aus; seine Backend-Implementierung erfüllt diesen Vertrag.

**Präsentationsverträge** bieten aufgabengerechte Ansichten: beobachteter Zustand, gewünschte Zielwerte, Auftragsstand und Steuerbarkeit. Die GUI arbeitet mit eigenen Identitäten und Absichten. Sie kennt weder technische Quellenbindungen noch die Auswahl eines SEN-Produktplugins.

Ein fehlendes Feld hat je Vertrag eine andere Bedeutung. Im bisherigen vollständigen Quellenlesestand zieht es einen Beitrag zurück. Für die vorgeschlagenen partiellen Bewegungsaufträge bedeutet ein nicht angegebener Parameter dagegen: diese Größe mit diesem Auftrag nicht ändern. Mindestens eine Größe muss angegeben sein. Eine Rücknahme oder Löschung eines Ziels benötigt bei Bedarf eine eigene ausdrücklich definierte Aktion.

Diese Trennung verlangt keine zusätzliche vollständige Objektkopie pro Schicht. Stabile fachliche Werttypen können gemeinsam verwendet werden. Eigene Nachrichten oder Ansichten werden dort gebildet, wo Rolle, Bedeutung oder Lebensdauer unterschiedlich sind.

## Auftragsstand und Wirkung

Für beide Bewegungsaktionen und die Objekterzeugung schlagen wir denselben Ablaufrahmen vor: lokal geprüft, Übergabe ausstehend, remote angenommen oder abgelehnt, anschließend gegebenenfalls Ausführung gemeldet. Die fachliche Bedeutung von Ausführung ist operationsspezifisch. Bei einer Zielvorgabe kann sie das Installieren des Ziels bedeuten; die Zielerreichung folgt getrennt.

Ein Transport-Timeout oder Verbindungsverlust nach möglicher Übergabe lässt den Ausgang offen. Daraus wird keine sichere Ausführungsablehnung abgeleitet. Späte, zu Lauf, Auftragskennung und Objekt passende Rückmeldungen dürfen diesen Kenntnisstand nachträglich auflösen. Doppelte oder ältere Rückmeldungen dürfen einen bereits weiter fortgeschrittenen Stand nicht zurücksetzen.

Eine fehlende Ergebnisfunktion des Backends wird als begrenzte Bestätigungsmöglichkeit sichtbar. Sie wird nicht durch einen erfundenen Erfolgsstatus ersetzt. Automatische Wiederholung benötigt eine nachgewiesene Idempotenzvereinbarung; insbesondere beim Erzeugen von Objekten kann ein blind wiederholter Auftrag Duplikate verursachen.

![Auftrag und Beobachtung](architecture/diagrams/20_command_evidence.svg)

## Zuständigkeiten im Code und gezielte Weiterentwicklung

| Vorhandener Baustein | Fachliche Einordnung und nächster Umgang |
|---|---|
| Qt-Runtime, Plugins und QueuedEventChannel | Technischer Unterbau für Ausführung und Wertzustellung; bestehende Thread-/Shutdown-Nachweise weiterverwenden |
| MotionObservation | Eigener Eingangsvertrag für Quellenbeiträge. Der technische Umschlag und wiederverwendbare Fachwerte liegen seit 0.6.0 in getrennten Headern. |
| MotionState | Gemeinsame Fachwerte für Beobachtung und Planung; die Rolle liegt im jeweiligen Nachrichtentyp. Weitere Zusammenführungsregeln bleiben fachlich zu bestimmen. |
| ContributionStore | Mechanik der Quellenbeiträge und Bindungslebensdauer; keine fachliche Autorität über die SE und keine allgemeine Auftragsverwaltung |
| MotionApplication und ProjectionEngine | Aktuell Projektion von Quellenbeiträgen. Neue Anwendungsfälle benötigen zusätzliche explizite Fachregeln und Ports; der Klassenname allein stellt diese noch nicht bereit. |
| VehicleSystems-Schema | Typ-/Erweiterbarkeits-Fixture. Die fachliche Gruppierung von Lichtern, Fahrwerk, Rufzeichen und Besatzung wird daraus nicht verbindlich abgeleitet. |
| Generator | Hilfsmittel für bereits fachlich bestimmte Standarddaten und Abbildungen. Regeln für Berechtigungen, Auftragswirkung und Zustandsübergänge werden bewusst entworfen. |

Die fachlichen Bereiche können in den vorhandenen beziehungsweise geplanten Fachbibliotheken wie `sim::entities`, `sim::environment` und `sim::communications` wachsen. `sim::application` setzt Anwendungsfälle um; `sim::state` verwaltet Beiträge und Lesestände. Die konkrete Ablage neuer Ports wird beim jeweiligen Implementierungsschritt festgelegt. Eine zusätzliche universelle Domain-Bibliothek mit allen Fachbereichen ist hier nicht beschlossen.

## Fachlicher Entscheidungsstand

| ID | Vor einer entsprechenden Implementierung zu klären |
|---|---|
| F-01 | Für den Prototyp vereinbart: Kurs über Grund, Geschwindigkeit über Grund und Höhe über MSL. Weitere Bezugsgrößen benötigen eigene explizite Verträge. |
| F-02 | Welche Beobachtungsquellen sind je Zustandsgruppe maßgeblich; welche Altersschwellen und Kohärenzregeln gelten? |
| F-03 | Wer erteilt die Steuerzuständigkeit, wie lange gilt sie und wie wird ihr Verlust wirksam? |
| F-04 | Welche Produktoperationen und Bestätigungen unterstützt die reale SE für Erzeugen, Zielsetzen und direktes Setzen? Welche Korrelation und Idempotenz sind möglich? |
| F-05 | Welche konfigurierten Zeitgrenzen, Ergebnisreihenfolgen und Wirkungsnachweise gelten je Operation? Zielerreichung benötigt gegebenenfalls Toleranz und Haltezeit. |
| F-06 | Welche Änderung einer Zustandsgruppe muss die SE gemeinsam ausführen können? Wie werden konkurrierende und bereits übergebene Aufträge behandelt? |

Die beiden getrennten Bewegungsaktionen sind als Anforderung bestätigt. Die Größen aus F-01 sind für den Prototyp vereinbart; die reale Produktunterstützung aus F-04 bleibt zu klären. Fehlende Produktkenntnis wird nicht durch Annahmen über SEN- oder FOM-Schreibfunktionen ersetzt.

## Nächster kleiner Implementierungsschritt

UC-01 aus [USE_CASES.md](USE_CASES.md) ist für B-01/B-02 mit einem beobachteten Live-Wert und einer davon getrennten Katalogvorgabe umgesetzt. Die Referenzprobe zeigt nach Live-Ausfall die letzte Beobachtung als veraltet und die Planung weiterhin separat. Dafür reichen eigene kleine Vertragsbeispiele und eine Testquelle; zusätzliche Threads sind nicht erforderlich.

Dieser Schnitt prüft Identität, fachliche Informationsrollen, Quellenverlust und eine unabhängige Ansicht. Er führt keine allgemeine Befehlsplattform ein. Nach Festlegung der jeweiligen offenen Punkte werden Erzeugen sowie beide Bewegungsaktionen schrittweise ergänzt. Die bisherigen technischen und generischen Vertragstests bleiben als Nachweise ihres ursprünglichen Umfangs bestehen.
