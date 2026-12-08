# Umsetzung der fachlichen Schritte

Arbeitsstand 08.12.2026. Auftrag: Schritte in Reihenfolge, ein separater Commit je Schritt. Der Benutzer hat den aktuellen Umfang auf Schritt 1 bis einschließlich Schritt 3 begrenzt. SEN-/SE-Unterlagen folgen für Schritt 4. Für spätere Steuerungsverträge sind Kurs über Grund, Geschwindigkeit über Grund und Höhe über MSL vereinbart.

## Schritt 1 Fachliche Verträge

Implementiert: EntityRef als eigene Identität mit Laufkontext, MotionPlan als eigene Planungsrolle, Katalogherkunft mit Revision und MotionWorkspaceView mit getrennten Beobachtungs-/Planungswerten. Fachliche Bewegungswerte werden geteilt. Die Standardprüfung der Werte funktioniert ohne künstliche Quellenbindung.

Die Ports sind synchron im Anwendungsthread und enthalten eigene Werte. Sie bewirken keine automatische Zustellung in einen anderen Thread. Eine registrierte Identität allein bestätigt keine Existenz in der SE.

Nachweis: C++17-Vertragsverbraucher role-contract und bestehende Vertrags-/Architekturprüfungen. Der ältere Fachentwurf und seine Gesamtbeschreibung bleiben der Entwurfsstand auf Grundlage 0.5.0; diese Seite verzeichnet die schrittweise Umsetzung.

## Schritt 2 Beobachtung und lokaler Katalog

Implementiert: MotionWorkspace verbindet beobachtete Lesestände und Planung an einer ausdrücklich zugeordneten Identität. Der vorhandene Beobachtungskern bleibt für Quellenbindung und Istwertauswahl zuständig. Planungen besitzen einen eigenen Eingangsport und gelangen nicht in diese Auswahl.

Der eigene JSON-Katalogadapter liest eine Datei vollständig und prüft Schema, Feldtypen, Einheitenregeln, positive Revision sowie eindeutige Eintrags-/Entitätskennungen. Erst danach gibt er eigene Werte zurück. Sein öffentliches Interface bleibt Qt-frei; intern verwendet er die vorhandene QtCore-JSON-Verarbeitung. Der Kern einschließlich Workspace ist weiterhin ohne Qt baubar. Der Dateiimport ist synchron und gehört bei späterer GUI-Anbindung in einen geeigneten Ladeablauf. Limits: 1 MiB und 1.000 Einträge; Revisionen bis 2^53-1.

Eine höhere Katalogrevision desselben Ursprungs ersetzt die komplette Planung; fehlende Werte ziehen deren frühere Planungswerte zurück. Gleiche/ältere Revisionen werden abgewiesen. Ein anderer Katalog-/Eintragsursprung wird nicht still bevorzugt. Der Import ist eine Wertliste, kein transaktionaler Laufzeitabgleich ganzer Kataloge und kein Dateiwächter.

Nachweise: workspace-contract prüft B-01/B-02, Quellenentfernung, eigene Lesestände, Planversion/-identität, Reentranz und Aufruferthread. catalog-contract prüft den echten begrenzten Dateiimport und fehlerhafte Eingaben. scenario-probe liest examples/scenario-catalog.json und zeigt Live-Beobachtung 1.500 m, Planung 1.200 m sowie Quellenverlust.

Im Dev Container: bash scripts/build.sh, danach ./build/gcc12-debug/bin/sim-scenario-probe examples/scenario-catalog.json. Registrierte eigene Identitäten sind keine Bestätigung der SE-Existenz. Beobachtungskern und Workspace werden für denselben Lauf und Anwendungsthread verbunden.

## Schritt 3 Datenkern gezielt ausrichten

Noch offen: technischer Beobachtungsumschlag und wiederverwendbare Feldwerte in getrennten Headern; Katalogabbildung ohne Feldlisten von Hand; Nachweis einer zusätzlichen Standardgröße ohne Änderung an Store, Projektionsmotor oder Katalogparser.

## Danach

Schritt 4 und Schritt 5 werden erst nach Bereitstellung der SE-Unterlagen fortgesetzt. Die vereinbarten beiden Bewegungsaktionen bleiben getrennte Operationen. Die bestehenden technischen Runtime-Nachweise sind keine Nachweise einer echten SEN-Verbindung oder der neuen Auftragsfälle.
