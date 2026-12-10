# Einstieg und gemeinsame Weiterentwicklung

Die Architektur soll von einem größeren Team und später auch von anderen Teams verwendet werden. Dazu müssen Implementierung, Vertragsregeln, Begründungen und offene Fragen getrennt erkennbar sein. Dieser Leitfaden beschreibt den Arbeitsstand; er ersetzt keine organisationsspezifische Freigabe.

## Empfohlener Leseweg

1. [Fachmodell](DOMAIN_MODEL.md) und [Anwendungsfälle](USE_CASES.md): fachlicher Arbeitsentwurf und nächste Abnahmeszenarien.
2. [Bewegungsdatenkern](MOTION_CORE.md): vorhandener ausführbarer Projektionsprototyp und dessen Regeln.
3. [ARCHITECTURE.md](ARCHITECTURE.md): Systemgrenze, Bibliotheken und implementierter Umfang.
4. [GLOSSARY.md](GLOSSARY.md): gemeinsame Begriffe.
5. [WORKFLOWS.md](WORKFLOWS.md): Start, Datentransport, Stop und Zerstörung.
6. [THREADING.md](THREADING.md): verbindliche Ausführungskontexte und Lebensdauer.
7. [REQUIREMENTS.md](REQUIREMENTS.md) und [ADR 0003](adr/0003-session-control-event-channels.md): Gründe und Alternativen.
8. [Backend.hpp](../libs/sim_source_api/include/sim/source/Backend.hpp), [BackendSessionController.hpp](../libs/sim_qt_runtime/include/sim/qt_runtime/BackendSessionController.hpp), danach Probe und Implementierung.
9. [Zielbild und UML](architecture/README.md): geplante fachliche Erweiterungen; nicht mit bereits vorhandener Funktionalität verwechseln.

## Einen neuen Adapter ergänzen

Ein Adapter implementiert die eigenen Factory-/Session-Interfaces und registriert seine Factory als Qt-Plugin. Metadaten, Descriptor und tatsächliche Fähigkeiten müssen zusammenpassen. Die Factory ist zustandslos/reentrant; veränderlicher Zustand gehört in Sessions.

Vor der Anbindung werden Ausführungskontext, Startverhalten, Stop-/Join-Garantie, Sequenzvergabe und Fehlerbehandlung beschrieben. Der Adapter darf aus fremden Threads nur eigene Wertnachrichten veröffentlichen. Er muss eine abgelehnte Veröffentlichung behandeln und alle Datenlieferanten vor Session-Zerstörung beenden.

Ein Adapter ist kein Anlass, fremde Typen in `sim::source_api` aufzunehmen. Für fachliche Daten wird der passende eigene Port entworfen. Eine weitere Datenquelle darf eigene Fähigkeiten und andere Laufzeitmechanismen besitzen, solange die vereinbarten Verträge eingehalten werden.

## Fachliche Erweiterungen entwerfen

Für Lichter, Fahrwerke, Wetter oder Kommunikation werden zunächst Anwendungsfall, Bedeutung, Identität, Zeitbasis, Autorität und Lebensdauer geklärt. Der Ablauf dafür steht in [DOMAIN_MODEL.md](DOMAIN_MODEL.md). Ein Positionszustand ist kein Funkspruch und keine Befehlsbestätigung.

Danach werden eigener Datenvertrag, Adapterabbildung, Zusammenführung und Präsentationsansicht bestimmt. Erst anschließend wird festgelegt, welche Ausführungskontexte tatsächlich nötig sind. Die technische Diagnosevariante ist kein Ersatz für diese Modellierung.

## Standardfelder ergänzen

Nach fachlicher Festlegung beschreibt [SCALING.md](SCALING.md) den konkreten Autorenworkflow. Eine Generatorergänzung ersetzt die Klärung der Informationsrolle und der Regeln nicht. Eigene Feldschemas definieren Quellen- und Ansichtsfelder getrennt. Generator ausführen, erzeugte Änderungen mitprüfen und die fachliche Adapterabbildung ergänzen. Standardmechanik wird nicht erneut von Hand durch alle Layer geschrieben. Neue Geschäftsbedeutung, Berechnungen und Ereignislebenszyklen bleiben bewusst zu entwerfen.

## Änderungen gemeinsam prüfbar machen

Ein Review beschreibt den konkreten Auslöser, das neue Verhalten, betroffene Verträge und ausgeführte Nachweise. Bei Vertragsänderungen werden Aufrufer, Kommentare, Tests, Beispiele, UML und Exporte gemeinsam aktualisiert. Eine Entscheidung mit wesentlichen Alternativen erhält ein ADR mit Status und Folgen.

Öffentliche C++-Änderungen brauchen einen Migrationshinweis und eine passende Paketversion. Eine unveränderte Qt-IID ist kein Beweis für beliebige binäre Kompatibilität. Framework-Verbraucher benötigen ein gemeinsam vereinbartes SDK und eine Unterstützungs-/Versionspolitik.

Die Review-Fragen stehen in [REVIEW.md](REVIEW.md). [VALIDATION.md](../VALIDATION.md) trennt ausgeführte Prüfungen von offenen Zielumgebungen.

## Vor einer Freigabe als Framework

Gemeinsam mit den nutzenden Teams müssen API, Toolchain, Fehler-/Stop-Verträge und Änderungsregeln vereinbart werden. [QT_PRESENTATION.md](QT_PRESENTATION.md) ergänzt den Lesepfad um Rollen, Feldbesucher und Modellabschluss. SEN-Testmodellproben bis 4e sind vom Benutzer bestätigt. Der [QML-Einstieg](QML_STUDIO.md) erklärt die lesende Anwendung, ihre private Verdrahtung und den Quick-Container. Produkt-SE und Schreibverträge bleiben offen.

Die vorliegenden Texte machen diese Grenzen sichtbar. Sie behaupten keine bereits abgeschlossene Freigabe und keinen Nachweis aller zukünftigen Fachpfade.
