# Umsetzung der fachlichen Schritte

Arbeitsstand 10.12.2026. Auftrag: Schritte in Reihenfolge, ein separater Commit je Schritt. Schritte 1–3 sind abgeschlossen. Nach Bereitstellung des öffentlichen SEN-Repositories hat der Benutzer die nächsten technischen Teilschritte freigegeben und den Basistest aus 4b nach der Shutdown-Korrektur bestätigt. Produkt-/FOM-Bindings liegen laut Benutzer weiterhin nicht vor. Für spätere Steuerungsverträge sind Kurs über Grund, Geschwindigkeit über Grund und Höhe über MSL vereinbart.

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

Implementiert: MotionValues.hpp und VehicleSystemsValues.hpp enthalten wiederverwendbare Fachwerte und Enums. Die bisherigen Motion.hpp-/VehicleSystems.hpp-Header enthalten den Quellenumschlag und behalten die bisherigen Includes nutzbar. Eigene Identität und Simulationszeit liegen in Identity.hpp; Quellenbindung liegt in Observation.hpp. Die Architekturprüfung kontrolliert die Trennung transitiv für Fachwerte, Plan und Workspace-Ansicht.

Die erzeugte Funktion visit_values führt den Katalogadapter über die typisierten Felder. Für die bereits unterstützten Zahlen-/Positionswerte gibt es keine handgeschriebene Feldliste im Parser. Neue Datentypen benötigen bei Bedarf eine ausdrücklich implementierte Konvertierung. Feldbeschreibung, Standardgrenzen, Projektion und Vergleiche entstehen weiter aus dem eigenen Schema.

schema-role-field-addition erweitert eine Kopie des Bewegungsschemas um vertical_speed_mps und den eigenen Ansichtsnamen climb_rate_mps. Derselbe Katalogparser liest einen Planwert 7 m/s, dieselbe Anwendung verarbeitet eine Beobachtung 3 m/s. Die Ansicht zeigt beide Rollen getrennt; die zusätzliche Bereichsregel wird auch für Planung geprüft. Store, Projektionsmotor, Workspace und Parser erhalten für diese Feldaddition keine feldspezifische Codeänderung.

Dieser Meilenstein führte Paketversion 0.6.0 ein. Beobachtungsansichten tragen ihre Laufkennung; der Workspace prüft den verbundenen Kontext. Der aktuelle SDK-Stand ist 0.8.0; Verbraucher neu bauen und find_package(SimBackend 0.8 CONFIG REQUIRED) verwenden.

![Implementierter Beobachtungs- und Planungspfad](architecture/diagrams/21_observation_planning.svg)

| Bibliothek | Verantwortung | Grenze |
|---|---|---|
| sim::entities | Eigene Fachwerte, Planungsrolle und eigene Eingangsports | Keine Qt-/SEN-Typen |
| sim::application | Beobachtungsprojektion und MotionWorkspace | Synchron im geprüften Anwendungsthread |
| sim::catalog_adapter | Begrenzter JSON-Dateiimport in eigene Planwerte | QtCore ausschließlich privat |
| sim::presentation_api | Beobachtung und Planung in einer eigenen Ansicht | Kein Quellenobjektschlüssel oder Backend-Zugriff |

Der Katalogimport ersetzt keine fachliche Autoritätsprüfung aller künftigen Quellen. Geprüft sind B-01/B-02 und die vereinbarten Demo-Größen. Weitere UC-01-Regeln sowie Erzeugen, beide Steueraktionen, produktive SE-Abbildung und QML folgen nach den jeweiligen offenen Entscheidungen.

## Schritt 4 Technische SEN-Integration

Teilschritt 4a stellt die optionale SEN-SDK bereit. 4b ergänzt eine endliche eingebettete Qt-Plugin-Referenzprobe; der Benutzer bestätigt den erfolgreichen Basistest nach caa1f94. Der Nachweis betrifft ein eigenes Testmodell und einen lokalen Bus innerhalb eines Prozesses.

Teilschritt 4c trennt Verantwortlichkeiten auch in den Buildzielen: sim_sen_demo_adapter enthält ausschließlich MotionReader. sim_sen_demo_fixture unter tests/support enthält ScenarioProducer und den endlichen TestKernel-Ablauf. Das generierte Testprotokoll liegt in sim_sen_demo_model und ist für beide eine private Abhängigkeit. Zwei SEN-Komponenten kommunizieren über eigene Teilnehmer am selben lokalen Bus; sie teilen keine Flugzeugzeiger miteinander. Reader-Gruppe 3 wird vor Producer-Gruppe 2 heruntergefahren. Der Benutzer hat alle Tests dieses Stands (87387f7) bestätigt. [SEN_INTEGRATION.md](SEN_INTEGRATION.md) beschreibt Konfiguration, Lebensdauer und Wiederholungsbefehle.

Teilschritt 4d ergänzt eine eigenständige Mehrbus-Fixture mit zwei Readern und zwei Produzenten. Die erste Datenversorgung endet gezielt, während die zweite weitere Objekte und Werte liefert. sen-probe-contract prüft eigene Wertnachrichten ohne Qt/SEN, darunter gleiche Objektkennungen und absichtliche Wertevermischung. Der Benutzer hat alle Tests dieses Stands (1b1aab6) bestätigt. [SEN_MULTIBUS.md](SEN_MULTIBUS.md) erklärt Zuordnung, Stoppsignal und Grenzen.

Teilschritt 4e verbindet den Bewegungsport mit regulären Sessions über IMotionFeedSource und SessionSetup. sim::motion_runtime puffert eigene Werte und schließt offene Datenversorgungen vor finished. Der Benutzer bestätigt alle Tests einschließlich sen-session-integration für 1359bf7. [MOTION_RUNTIME.md](MOTION_RUNTIME.md) erklärt Portbindung und Abschluss.

Das aktuelle SDK hat Version 0.8.0. Verbraucher und Plugins neu bauen und find_package(SimBackend 0.8 CONFIG REQUIRED) verwenden. Die Grund-Factory-IID und ihre virtuellen Methoden bleiben unverändert. Neue Fachports werden gruppenweise ergänzt; zusätzliche Bewegungsfelder erfordern keine Runtime-Schnittstelle pro Feld.

## Danach

Teilschritt 4f ergänzt unabhängig von fehlenden Produkt-FOMs den lesenden Qt-Präsentationsadapter. MotionWorkspaceModel konsumiert nur eigene Workspace-Ansichten und liefert Qt-Rollen. Die gemeinsame Kanalmechanik wurde ohne Verhaltensänderung nach sim::qt_support verschoben. Die End-to-End-Probe verbindet geladenes Qt-Testbackend, echten JSON-Katalog, Fachkern und Modell. Eine Schema-Erweiterungsprobe trägt ein zusätzliches Feld mit eigenem Ansichtsnamen bis in beobachtete und geplante Qt-Rollen. [QT_PRESENTATION.md](QT_PRESENTATION.md) beschreibt Grenzen und den zusätzlichen Modellabschluss. QML-Oberfläche und Schreibaktionen bleiben weitere Schritte.

Der Produktteil von Schritt 4 und Schritt 5 benötigen weiterhin die SE-Unterlagen und die jeweiligen fachlichen Entscheidungen zu Zuständigkeit und Auftragsbestätigung. Die vereinbarten beiden Bewegungsaktionen bleiben getrennte Operationen. Die lokalen SEN-Proben bestätigen weder eine Verbindung zur fremdverantworteten SE noch die neuen Auftragsfälle. Netzwerktransport und Produkt-Mapping werden nicht aus dem lokalen Mehrbustest abgeleitet.
