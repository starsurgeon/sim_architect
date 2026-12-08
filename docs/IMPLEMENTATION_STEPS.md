# Umsetzung der fachlichen Schritte

Arbeitsstand 08.12.2026. Auftrag: Schritte in Reihenfolge, ein separater Commit je Schritt. Der Benutzer hat den aktuellen Umfang auf Schritt 1 bis einschließlich Schritt 3 begrenzt. SEN-/SE-Unterlagen folgen für Schritt 4. Für spätere Steuerungsverträge sind Kurs über Grund, Geschwindigkeit über Grund und Höhe über MSL vereinbart.

## Schritt 1 Fachliche Verträge

Implementiert: EntityRef als eigene Identität mit Laufkontext, MotionPlan als eigene Planungsrolle, Katalogherkunft mit Revision und MotionWorkspaceView mit getrennten Beobachtungs-/Planungswerten. Fachliche Bewegungswerte werden geteilt. Die Standardprüfung der Werte funktioniert ohne künstliche Quellenbindung.

Die Ports sind synchron im Anwendungsthread und enthalten eigene Werte. Sie bewirken keine automatische Zustellung in einen anderen Thread. Eine registrierte Identität allein bestätigt keine Existenz in der SE.

Nachweis: C++17-Vertragsverbraucher role-contract und bestehende Vertrags-/Architekturprüfungen. Der ältere Fachentwurf und seine Gesamtbeschreibung bleiben der Entwurfsstand auf Grundlage 0.5.0; diese Seite verzeichnet die schrittweise Umsetzung.

## Schritt 2 Beobachtung und lokaler Katalog

Noch offen: eigener Anwendungsfall, JSON-Katalogadapter, Konsolenprobe und fachliche Abnahmen B-01/B-02. Ein Katalogplan soll nach Live-Ausfall nicht zum aktuellen Beobachtungswert werden.

## Schritt 3 Datenkern gezielt ausrichten

Noch offen: technischer Beobachtungsumschlag und wiederverwendbare Feldwerte in getrennten Headern; Katalogabbildung ohne Feldlisten von Hand; Nachweis einer zusätzlichen Standardgröße ohne Änderung an Store, Projektionsmotor oder Katalogparser.

## Danach

Schritt 4 und Schritt 5 werden erst nach Bereitstellung der SE-Unterlagen fortgesetzt. Die vereinbarten beiden Bewegungsaktionen bleiben getrennte Operationen. Die bestehenden technischen Runtime-Nachweise sind keine Nachweise einer echten SEN-Verbindung oder der neuen Auftragsfälle.
