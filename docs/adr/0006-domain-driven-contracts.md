# ADR 0006 Fachmodell als Grundlage der Verträge

Datum 08.12.2026. Status: Vorgehen mit dem Benutzer vereinbart; fachliche Vertragsregeln als Arbeitsentwurf. Grundlage ist die implementierte Version 0.5.0. Diese Entscheidung ergänzt ADR 0004 und ADR 0005.

Fortschreibung 0.6.0: Der erste Beobachtungs-/Planungsschnitt B-01/B-02 ist umgesetzt und geprüft; die weiteren Auftragsfälle bleiben Entwurf. [IMPLEMENTATION_STEPS.md](../IMPLEMENTATION_STEPS.md) beschreibt die beauftragten Schritte 1–3.

## Kontext

Der technische Prototyp klärt Qt-Plugins, Threading, Lebensdauer und die Skalierung typisierter Quellenbeiträge. Eigene Typen schaffen eine Integrationsgrenze. Ihre bislang am Datenempfang ausgerichtete Struktur definiert jedoch noch keine ausreichenden fachlichen Anwendungsfälle.

Eine aus Quellenfeldern abgeleitete GUI könnte beobachtete Werte, geplante Anfangswerte und Benutzerabsichten vermischen. Die fremdverantwortete SE behält die Entscheidung über tatsächliche Objektzustände und Auftragsausführung. Diese Verantwortlichkeiten müssen die eigenen Verträge ausdrücken.

## Entscheidung

Anwendungsfälle bestimmen Begriffe, Identität, Regeln und benötigte Fähigkeiten. Daraus werden eigene Eingangs-, Anwendungs-, Ausgangs- und Präsentationsverträge abgeleitet. Backend-/Produktadapter erfüllen diese Verträge durch explizite Abbildungen. Der Generator unterstützt anschließend geeignete Standardmechanik.

Die ersten Fälle sind Objektbeobachtung, Erzeugungsanforderung und Bewegungsänderung. Der Benutzer verlangt sowohl Zielvorgaben als auch direkte Zustandssetzung; sie erhalten getrennte Operationen und Fähigkeiten. Auftrag, gemeldete Ausführung und beobachtete Wirkung werden gesondert geführt.

Katalogvorgaben bleiben Planung. Sie werden bei Live-Ausfall nicht als aktueller Beobachtungsersatz interpretiert. Schreibzuständigkeit wird unabhängig von lesender Quellenpriorität bestimmt. Technische Bindungslebensdauer und fachliches Existenzwissen bleiben unterscheidbar.

## Alternativen und Folgen

| Alternative | Bewertung |
|---|---|
| Backend-Felder weiterhin direkt zum Anwendungsmodell ausbauen | Fachliche Bedeutung und Steuersemantik würden von Produktdetails abhängig bleiben. |
| Den technischen Prototyp vollständig ersetzen | Verwirft bereits nutzbare Nachweise zu Zustellung, Plugins und Lebensdauer ohne fachlichen Gewinn. |
| Eine zusätzliche identische DTO-Kopie pro Schicht einführen | Erhöht den Pflegeaufwand. Neue Verträge entstehen bei unterschiedlicher Rolle oder Bedeutung; stabile Fachwerte können geteilt werden. |
| Sämtliche Fachbereiche und Regeln sofort generisch modellieren | Bindet zu viele unbestimmte Entscheidungen. Die nächsten Schritte folgen konkreten Anwendungsfällen. |

Die technische Grundlage wird weiterverwendet. Der aktuelle ContributionStore bleibt Quellenmechanik, der aktuelle MotionApplication-Pfad bleibt ein Projektionsbeispiel. Fachliche Verträge, neue Anwendungsfälle und deren Codezuordnung werden schrittweise ergänzt. Eine automatische Umbenennung oder neue universelle Domain-Bibliothek ist nicht beschlossen.

## Nächster Prüfschnitt

Zuerst werden beobachtete Bewegung und Katalogplanung an einer eigenen Identität getrennt dargestellt. Nach Live-Ausfall bleibt der letzte beobachtete Wert als veraltet erhalten. Die Planung bleibt separat sichtbar. Dieser Schnitt überprüft eine fachlich bedeutsame Grenze mit wenig neuer Infrastruktur.

[DOMAIN_MODEL.md](../DOMAIN_MODEL.md) beschreibt Begriffe, Zuständigkeiten und offene Entscheidungen. [USE_CASES.md](../USE_CASES.md) enthält Abläufe und künftige Abnahmeszenarien. Deren offene Größen-, Autoritäts- und Produktfragen werden vor der jeweiligen Implementierung geklärt.
