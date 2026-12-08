# Beobachten und Steuern der Synthetic Environment

Stand 08.12.2026. **Fachlicher Arbeitsentwurf**, aufbauend auf [DOMAIN_MODEL.md](DOMAIN_MODEL.md). Die Anwendungsfälle beschreiben gewünschtes Verhalten und künftige Abnahmeszenarien. B-01/B-02 sind seit 0.6.0 durch workspace-contract und scenario-probe nachgewiesen. Die übrigen Szenarien bleiben künftige Abnahmen; [IMPLEMENTATION_STEPS.md](IMPLEMENTATION_STEPS.md) beschreibt den Codezuschnitt. Der dritte Anwendungsfall enthält die vom Benutzer bestätigten getrennten Aktionen Zielvorgabe und direkte Zustandssetzung.

## Gemeinsamer Rahmen

Der Bediener arbeitet mit eigenen Objektidentitäten und einem ausdrücklich benannten Simulationslauf. Die Anwendung übersetzt seine Absicht in einen fachlichen Auftrag. Eine zuständige externe Ausführungsstelle übernimmt die SE-Operation. Der Backend-/Produktadapter bildet eigene Verträge auf deren konkrete Schnittstelle ab.

Die Anwendung unterscheidet lokal angenommene Anfragen, remote angenommene Aufträge, gemeldete Ausführung und beobachtete Wirkung. Ein Schritt liefert nur den dafür vereinbarten Nachweis. Beobachtungen und Auftragsrückmeldungen dürfen unabhängig eintreffen. Der lokale Szenariokatalog liefert Vorlagen und Planung; ein SE-Backend liefert tatsächliche Beobachtungen und gegebenenfalls Ausführungsmöglichkeiten.

## UC-01 Vorhandenes Objekt beobachten

**Ziel:** Der Bediener erkennt die letzte belastbare Beobachtung eines Objekts, deren Datenlage und getrennte geplante Werte. Mehrere technische Quellenobjekte können zu derselben eigenen Identität gehören.

**Voraussetzungen:** Der Simulationslauf ist bekannt. Eine explizite Zuordnung oder ein fachlich geprüftes Korrelationsverfahren ordnet Quellenobjekte zu. Die Auswahlpolitik legt fest, welche Beobachtungen verwendbar sind. Ein gleicher Anzeigename allein genügt nicht.

**Normalablauf:**

1. Ein Adapter meldet eigene Beobachtungswerte mit Quellenkontext und Zeitbezug.
2. Die Eingangsverarbeitung prüft Lauf, Bindung und Reihenfolge. Die fachliche Verarbeitung prüft Bedeutung, Autorität und gegebenenfalls Kohärenz der Zustandsgruppe.
3. Die Anwendung aktualisiert den beobachteten Lesestand der eigenen Entität. Planung aus dem Katalog wird in einer eigenen Informationsrolle geführt.
4. Die Präsentation erhält eine aufbereitete Ansicht mit Identität, beobachteten Größen, Zeit-/Versorgungszustand und getrennt gekennzeichneter Planung.
5. Änderungen am beobachteten Zustand, an seiner Verwendbarkeit oder an der Planung erzeugen die dafür vereinbarte Änderungsbenachrichtigung.

**Abweichungen:** Bei Quellenverlust bleibt ein letzter Beobachtungswert gemäß Fachpolitik als veraltet erhalten. Fehlende Daten werden nicht als null ausgegeben. Die Entfernung einer Quellenbindung entfernt deren Beitrag, ohne damit die SE-Entität als gelöscht zu erklären. Andere Beobachtungsquellen können weiter liefern. Ein bestätigter Objektverlust und ein Laufwechsel werden eigenständig verarbeitet. Geplante Katalogwerte ersetzen keine ausgefallenen Beobachtungen.

**Ergebnis:** Die GUI kann aktuelle, veraltete, unbekannte und geplante Informationen verständlich unterscheiden. Ihre Ansicht enthält keine SEN- oder Quellenbindungsobjekte.

![Beobachtung und Planung](architecture/diagrams/19_observe_plan.svg)

**Abnahmeszenarien: B-01/B-02 geprüft, übrige geplant.**

| ID | Ausgangslage und Auslöser | Erwartetes Verhalten |
|---|---|---|
| B-01 | Katalog plant 1.200 m; Live-Quelle beobachtet 1.500 m MSL. | 1.500 m erscheinen als Beobachtung, 1.200 m getrennt als Planung. |
| B-02 | Danach fällt die Live-Quelle aus. | Letzte 1.500 m werden als veraltet gekennzeichnet; 1.200 m werden nicht zum aktuellen Flugzustand. |
| B-03 | Ein Quellenobjekt verschwindet, ein anderes beschreibt dieselbe EntityRef weiter. | Nur der entsprechende Beitrag wird entzogen; keine automatische fachliche Löschung. |
| B-04 | Zwei unkorrelierte Objekte haben denselben Anzeigenamen. | Keine automatische Zusammenlegung. |
| B-05 | Nach Laufwechsel trifft eine alte Nachricht ein. | Keine Änderung der Entität des neuen Laufs. |
| B-06 | Zwei Quellen liefern Richtung und Geschwindigkeit mit ungeklärter Zeitkohärenz. | Keine stillschweigende Behauptung eines gemeinsam beobachteten Bewegungsvektors. |

## UC-02 Neues Simulationsobjekt anfordern

**Ziel:** Der Bediener fordert anhand einer Vorlage ein Objekt in der SE an und kann den Erzeugungsauftrag bis zum verfügbaren Nachweis verfolgen.

**Voraussetzungen:** Eine eigene versionierte Vorlage ist ausgewählt. Die erforderliche Anfangskonfiguration ist vollständig und fachlich gültig. Ein ausdrücklich bestimmtes Backend unterstützt das Erzeugen dieser Objektart und darf im betreffenden Lauf handeln. Katalogzugriff allein begründet keine Erzeugungsfähigkeit.

**Normalablauf:**

1. Der Bediener wählt eine Vorlage und gibt die benötigten Anfangswerte an. Die konkrete Vorlagenversion wird für diese Anfrage festgehalten.
2. Die Anwendung prüft Bedeutung, Werte, benötigte Fähigkeiten und Ausführungszuständigkeit. Sie erzeugt eine eigene Auftragskennung und gegebenenfalls eine vorgemerkte EntityRef.
3. Die Präsentation zeigt einen laufenden Erzeugungsauftrag oder einen ausdrücklich ungeklärten Platzhalter. Dessen Existenz in der SE wird noch nicht behauptet.
4. Der Ausgangsport übergibt die fachliche Anforderung an das ausgewählte Backend. Der Adapter übersetzt sie in die unterstützte Produktoperation.
5. Die Anwendung verarbeitet korrelierte Annahme-, Ablehnungs- und Ausführungsmeldungen entsprechend den tatsächlichen Möglichkeiten des Backends.
6. Eine maßgebliche Zuordnung verbindet entdeckte SE-Objekte mit der eigenen Identität. Die Anwendung stellt die bestätigte Existenz und getrennt davon den verfügbaren beobachteten Zustand dar.

Das Backend kann einen Existenznachweis liefern, bevor alle Zustandsdaten verfügbar sind. Umgekehrt können Beobachtungen vor der Auftragsbestätigung eintreffen. Ihre Reihenfolge darf keine zweite eigene Entität erzeugen. Die Zuordnung benötigt eine zuverlässige Korrelation; Namen oder ähnliche Anfangspositionen sind dafür kein Ersatz. Solange diese Zuordnung fehlt, bleibt der Bezug des Erzeugungsauftrags zum entdeckten Objekt ungeklärt.

**Abweichungen:** Eine lokale ungültige Konfiguration führt zu einer Ablehnung vor der Übergabe. Ein nicht unterstützter Vorlagentyp wird nicht stillschweigend durch einen anderen Typ ersetzt. Nach möglicher Übergabe und Verbindungsabbruch bleibt der Ausgang ungeklärt, bis ein geeigneter Nachweis vorliegt. Eine Wiederholung ist nur mit vereinbarter Idempotenz oder einer ausdrücklich geklärten neuen Anforderung zulässig. Ein Laufwechsel invalidiert den alten Zielkontext.

**Ergebnis:** Die Anwendung kennt den Auftragsstand und das verfügbare Existenzwissen. Die SE bleibt Eigentümerin der tatsächlichen Objekte.

**Künftige Abnahmeszenarien:**

| ID | Ausgangslage und Auslöser | Erwartetes Verhalten |
|---|---|---|
| E-01 | Anfangskonfiguration ist ungültig. | Verständliche lokale Ablehnung; keine Backend-Übergabe. |
| E-02 | SE bestätigt die Objektexistenz; Bewegungsdaten fehlen noch. | Bestätigte Existenz und noch unbekannte Bewegungswerte sind unterscheidbar. |
| E-03 | Beobachtung trifft vor Bestätigung ein und wird später zuverlässig korreliert. | Eine gemeinsame eigene Identität; keine doppelte GUI-Entität. |
| E-04 | Nach Übergabe läuft eine Wartezeit ab. | Ausgang ungeklärt; keine automatische zweite Erzeugung. |
| E-05 | Vorlage ändert sich während des offenen Auftrags. | Die bereits übergebene Konfiguration behält ihre festgehaltene Version. |
| E-06 | Rückmeldung gehört zu einem alten Lauf oder einer anderen Auftragskennung. | Sie verändert nicht den aktuellen Erzeugungsauftrag. |

## UC-03 Bewegung eines vorhandenen Objekts ändern

**Gemeinsames Ziel:** Der Bediener führt eine ausdrücklich benannte Bewegungsaktion aus. Beobachtete Werte, gewünschte Zielwerte und Auftragsstände bleiben unterscheidbar.

**Gemeinsame Voraussetzungen:** EntityRef, Lauf und technische Zielbindung sind aktuell. Die jeweilige Operation ist fachlich anwendbar, vom ausgewählten Backend unterstützt und aktuell zulässig. Die Lesbarkeit eines Felds erfüllt diese Voraussetzungen nicht. Eine unscharfe Bezeichnung wie `Kurs` wird vor der Implementierung einem eindeutigen Größenbegriff zugeordnet; siehe F-01 im [Fachmodell](DOMAIN_MODEL.md).

### UC-03a Zielbewegung anfordern

**Absicht:** Die SE soll benannte Bewegungsziele übernehmen und ihre eigene Simulation entsprechend weiterführen. Die Fähigkeit kann beispielsweise für eine festgelegte Richtungsgröße, Höhenreferenz und Geschwindigkeitsart angeboten werden.

**Ablauf:** Der Bediener gibt eindeutig bezeichnete Zielgrößen an. Die Anwendung prüft sie samt Zuständigkeit und übergibt einen Auftrag mit eigener Kennung. Die GUI zeigt die gewünschten Werte und den Auftragsstand separat zum beobachteten Zustand. Meldet das Backend die Übernahme des Ziels, ist damit die Zielsetzung bestätigt. Anschließend eintreffende Beobachtungen können die tatsächliche Bewegung und bei einer vereinbarten Regel auch Zielerreichung zeigen.

Das Beispiel „beobachtet 1.500 m, gewünschtes Ziel 2.000 m, Ziel übernommen“ lässt weiterhin 1.500 m als letzte Beobachtung sichtbar. Weder der lokale Aufruf noch eine Annahmemeldung setzen den beobachteten Wert auf 2.000 m.

### UC-03b Aktuellen Bewegungszustand direkt setzen

**Absicht:** Die SE soll benannte aktuelle Zustandsgrößen unmittelbar setzen. Diese Operation ist fachlich von einer Zielvorgabe getrennt; sie benötigt eine eigene Backend-Fähigkeit und kann andere Einschränkungen besitzen.

**Ablauf:** Der Bediener wählt die direkte Zustandssetzung und benennt die zu setzenden Größen. Die Anwendung prüft den Auftrag und übergibt ihn an die dafür zuständige Ausführungsstelle. Die GUI zeigt den ausstehenden Setzauftrag. Eine ausdrücklich vereinbarte Ausführungsmeldung wird als solche angezeigt. Geeignete neue Beobachtungen aktualisieren den beobachteten Zustand unabhängig davon.

„Unmittelbar setzen“ beschreibt die gewünschte SE-Operation. Die Anwendung besitzt damit keine Zusage über eine lokale synchrone Ausführung oder die Reihenfolge der Rückmeldungen. Unterstützt das Backend ausschließlich Zielvorgaben, wird dieser Setzauftrag als nicht unterstützt behandelt. Eine Zielvorgabe wird nicht als Ersatz ausgeführt.

### Gemeinsame Parameter und Fehlerfälle

Die vorgeschlagenen Aufträge sind partiell: nicht angegebene Größen bleiben durch diesen Auftrag unverändert; mindestens eine Größe ist angegeben. Benötigt die SE zur Umsetzung zusätzliche gekoppelte Größen, muss die Abbildung deren Gültigkeit und gemeinsamen Zeitbezug gewährleisten. Ein stilles Ergänzen aus beliebigen veralteten Lesewerten ist unzulässig.

Alle angegebenen Größen werden vor Übergabe gemeinsam validiert. Ob die SE mehrere Größen atomar übernehmen kann und wie eine teilweise Ausführung sichtbar wird, wird als Fähigkeit und Ergebnissemantik festgelegt. Bis dahin wird keine Atomarität behauptet. Ebenso werden konkurrierende Ziel- und Setzaufträge erst nach einer expliziten Konfliktregel zugelassen.

Ein unbekannter Ausgang nach Timeout bleibt ungeklärt. Späte korrelierte Rückmeldungen dürfen ihn auflösen. Quellenfallback für Beobachtungen wechselt nicht automatisch das Backend eines bereits übergebenen Steuerauftrags. Der Verlust der Steuerzuständigkeit oder ein Bindungswechsel verhindert neue Übergaben im alten Kontext.

Ein Wirkungsnachweis verwendet geeignete neue Daten im richtigen Lauf und Objektkontext. Numerische Nähe allein beweist keine Verursachung. Eine Zielvorgabe kann ohne Zielerreichung erfolgreich installiert sein. Eine direkte Zustandssetzung kann angewendet worden sein und anschließend durch die Simulation bereits weiter verändert werden.

**Künftige Abnahmeszenarien:**

| ID | Ausgangslage und Auslöser | Erwartetes Verhalten |
|---|---|---|
| M-01 | Zielhöhe 2.000 m angefordert, letzte Beobachtung 1.500 m. | Ziel und Beobachtung bleiben getrennt, auch nach Annahme des Auftrags. |
| M-02 | Backend unterstützt Zielvorgabe, aber keine direkte Zustandssetzung. | UC-03a kann angeboten werden; UC-03b wird verständlich als nicht unterstützt ausgewiesen. |
| M-03 | Nur eine bestimmte Höhenänderung ist angegeben. | Andere Größen werden durch diesen Auftrag nicht stillschweigend überschrieben. |
| M-04 | Ein Auftrag mit mehreren Größen enthält einen ungültigen Wert. | Lokale Ablehnung des gesamten Auftrags vor Übergabe. |
| M-05 | Nach möglicher Übergabe geht die Verbindung verloren; später trifft ein passender Nachweis ein. | Zunächst Ausgang ungeklärt, danach nachvollziehbare Auflösung. |
| M-06 | Eine höher priorisierte Beobachtungsquelle wird verfügbar. | Kein automatisches Umrouten eines bereits übergebenen Steuerauftrags. |
| M-07 | Der Zustand passt schon vor dem Auftrag zufällig zu den gewünschten Werten. | Keine erfundene Ausführungsbestätigung für diesen Auftrag. |
| M-08 | Der Lauf oder die Zielbindung wechselt vor einer neuen Übergabe. | Der alte Kontext wird abgewiesen; keine Zustellung an eine wiederverwendete Objektkennung. |
| M-09 | Das Backend meldet die Zustandssetzung als ausgeführt; ein späterer Messwert weicht wieder ab. | Bestätigte Operation und fortgesetzte Simulation sind getrennt nachvollziehbar. |
| M-10 | Eine ältere Annahmemeldung folgt einer bereits verarbeiteten Ausführungsmeldung. | Der Auftragsstand wird nicht zurückgesetzt. |

## Reihenfolge der nächsten Umsetzung

Der erste Schnitt hat B-01 und B-02 mit einer Live-Testquelle und einem echten lokalen JSON-Katalog umgesetzt und geprüft. B-03 bis B-06 ergänzen Identität und Beobachtungsregeln, sobald die benötigten Entscheidungen konkretisiert sind. Die vorhandenen 79 Motion-Vertragsprüfungen beschreiben weiter die bisherige generische Mechanik; sie sind keine bereits bestandenen fachlichen Abnahmeszenarien dieser Seite.

Erzeugungs- und Steuerfälle folgen nach Festlegung ihrer jeweiligen offenen Fach-/Produktpunkte. Die Szenarien dienen dabei als Grundlage für kleine fachliche Tests. Zustandsübergänge, benötigte Ports und Präsentationsansichten werden aus dem jeweiligen Fall abgeleitet. Generator und Threading werden anschließend gezielt zur Umsetzung eingesetzt.
