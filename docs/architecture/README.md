# Architekturunterlagen: Implementierung und Zielbild

Implementierungsstand 0.9.0; Dokumentation 10.12.2026. Einstieg: [Teameinstieg](../TEAM_GUIDE.md), [Architektur](../ARCHITECTURE.md), [Ablauf](../WORKFLOWS.md), [Thread-Vertrag](../THREADING.md).

## Gemeinsame Gesamtbeschreibung

[Offline-HTML](SIM_Architektur_UML.html) und [PDF](SIM_Architektur_UML.pdf) enthalten dieselben fachlichen Quellen. Teil A enthält den fachlichen Arbeitsentwurf mit [Fachmodell](../DOMAIN_MODEL.md), [Anwendungsfällen](../USE_CASES.md) und ADR 0006. Teil B beschreibt den implementierten Backend-Unterbau und Bewegungsdatenkern einschließlich Glossar, Ablauf, Anforderungen, Entscheidungen und Migration. Teil C beschreibt das geplante fachliche Gesamtzielbild.

- Sicht 22: [SEN-Referenzintegration](../SEN_INTEGRATION.md), vom Benutzer bestätigte Einbus-Basis mit getrennter Testquelle, Reader und privater Modellbibliothek (4c).
- Sicht 23: [SEN-Mehrbusbasis](../SEN_MULTIBUS.md), unabhängige Quellenlebensdauer (4d; vom Benutzer bestätigt).
- Sicht 24: [Session und Bewegungsport](../MOTION_RUNTIME.md), bis 4e vom Benutzer bestätigt.
- Sichten 27/28: [QML-Anwendung](../QML_STUDIO.md), Modulgrenze, private Verdrahtung und asynchrones Schließen.
- Sichten 25/26: [Qt-Präsentationsadapter](../QT_PRESENTATION.md), Bibliotheksgrenzen, Feldabbildung und eigener Modellabschluss.
- Sichten 18 und 20: fachlicher Arbeitsentwurf zur Vertragsableitung und Auftragswirkung.
- Sichten 19 und 21: implementierter Beobachtungs-/Planungsschnitt B-01/B-02; [Umsetzung](../IMPLEMENTATION_STEPS.md).
- Sichten 01-12: geplante Fachbibliotheken, Datenmodelle, Discovery, Aggregation und GUI.
- [13: implementierte Qt-Bibliotheken](diagrams/13_qt_packages.svg).
- [14: implementierte Ereignisse und Session-Abschluss](diagrams/14_qt_events.svg).
- [15: implementierte technische Threadrollen und Zustellziele](diagrams/15_thread_contexts.svg).
- [16: implementierter Bewegungsdatenkern ohne Qt](diagrams/16_motion_core.svg).
- [17: eigene Schemas und gemeinsame Zustandsmechanik](diagrams/17_schema_scaling.svg).

Der [Skalierungsleitfaden](../SCALING.md) erklärt den Feldautorenworkflow und die Standardmechanik; [IMPLEMENTATION_STEPS.md](../IMPLEMENTATION_STEPS.md) beschreibt die Erweiterung auf 0.6.0 und den notwendigen Neubau der Verbraucher.

Die ursprüngliche Loader-Frage OD-03 ist inzwischen durch [ADR 0002](../adr/0002-qt-plugins-events.md) entschieden. Der Bewegungsdatenkern verwendet bereits eine begrenzte eigene Identitäts-/Auswahlpolitik; allgemeine Produktregeln, SEN-Binding, Zeitkohärenz, Persistenz, Medien und Befehlsbestätigung bleiben offen. Die technischen Test-Ergebnisse sind keine Abnahme dieser Fachpfade.

## Verbindliche Quellen und Exporte

Die aktiven Markdown-Seiten unter docs sind die Quelle für den technischen Teil. `target-model.json` enthält Texte und Tabellen des fachlichen Zielbilds. Die editierbaren PlantUML-Dateien und `style.iuml` liegen unter diagrams; `index.json` kennzeichnet jede Sicht als geplant oder implementiert.

`scripts/build_architecture_docs.py` erzeugt HTML und PDF aus diesen Quellen. Der Export enthält die SVG-Diagramme und im HTML zusätzlich ihre PlantUML-Quellen. Inhalte der Exporte nicht von Hand ändern.

`document-build.json` verzeichnet die Quell- und Exportprüfsummen. `scripts/check_documentation.py` prüft lokale Markdown-Links, veraltete Namen und nicht aktualisierte Exporte. Dieser Standardbibliotheks-Check läuft auch als CTest `documentation` und benötigt keine PDF-Pakete.

## Unterlagen erneut erzeugen

Die PDF-Erzeugung ist ein optionaler Dokumentationsschritt. Die Backend-Entwicklungsumgebung benötigt diese zusätzlichen Pakete nicht. Für die Pflege genügen ein Python-venv, ReportLab/svglib, Java, ein vorhandenes PlantUML-JAR und passende Schriften.

Beispiel unter Linux im Projektordner:

~~~bash
python3 -m venv build/docs-venv
build/docs-venv/bin/python -m pip install -r scripts/requirements-docs.txt
build/docs-venv/bin/python scripts/build_architecture_docs.py \
  --font-dir /usr/share/fonts/truetype/dejavu \
  --plantuml-jar /pfad/zu/plantuml.jar
python3 scripts/check_documentation.py
~~~

Verwendet und geprüft wurde PlantUML 1.2025.10. Für komplexe Layouts muss Graphviz erreichbar sein oder die PlantUML-Distribution ein geeignetes Layout mitbringen. Der Helfer lädt weder Java noch PlantUML noch Fonts automatisch herunter. Unter Windows kann `--font-dir` auf das installierte Calibri-Verzeichnis zeigen; die Schriften werden nicht mitgeliefert.

Ohne `--plantuml-jar` werden vorhandene SVGs verwendet. Nach einer Änderung an einer UML-Quelle zuerst mit dem JAR neu prüfen und rendern. Nach jeder PDF-Änderung alle Seiten rendern und visuell prüfen; Prüfsummen allein erkennen keine abgeschnittenen Texte oder unlesbaren Diagramme.

Die nachgewiesenen Prüfungen stehen in [PRUEFUNG.json](PRUEFUNG.json) und [VALIDATION.md](../../VALIDATION.md). Die Angabe, dass ein Export erzeugt wurde, ist keine automatische Behauptung einer Sichtprüfung.
