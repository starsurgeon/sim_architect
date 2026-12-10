# Architektur: quellenunabhängige Anwendung, explizite Session-Steuerung

Implementierungsstand 0.8.0; Dokumentation 10.12.2026. Der [Fachkern](MOTION_CORE.md), die [Motion-Runtime](MOTION_RUNTIME.md) und der [Qt-Präsentationsadapter](QT_PRESENTATION.md) bilden getrennte Bibliotheken. Das [Zielbild](architecture/README.md) beschreibt darüber hinaus Produktintegration, weitere Fachfamilien und GUI-Aktionen.

## Fachliche Ausrichtung der nächsten Schritte

[DOMAIN_MODEL.md](DOMAIN_MODEL.md) und [USE_CASES.md](USE_CASES.md) bilden den fachlichen Arbeitsentwurf. Die Modellierung beginnt bei Beobachtung, Erzeugungsanforderung und den getrennten Bewegungsaktionen Zielvorgabe sowie direkte Zustandssetzung. Daraus werden eigene Verträge und Adapteranforderungen abgeleitet. Quellenlesestand, Planung, Benutzerabsicht und beobachtete Wirkung haben unterschiedliche Rollen.

Der vorhandene Code ist die technische Grundlage und ein Projektionsprototyp. Die neuen Auftragsfälle und fachlichen Abnahmeszenarien sind noch nicht implementiert. [ADR 0006](adr/0006-domain-driven-contracts.md) ordnet die Weiterverwendung der Infrastruktur und die gezielte Überarbeitung der Modelle ein.

Der Beobachtungs-/Planungsschnitt B-01/B-02 ist seit 0.6.0 implementiert. [IMPLEMENTATION_STEPS.md](IMPLEMENTATION_STEPS.md) beschreibt MotionWorkspace, JSON-Katalogadapter, eigene Fachwerte und den Nachweis einer Feldaddition ohne Parser-/Storeänderung. Weitere Auftragsfälle bleiben Entwurf.

## Ausgangslage und Anforderungen

Wir verwenden eine fremdverantwortete Synthetic Environment mit mehreren SEN-Bussen. Produktbezogene NETN-/FOM-Modelle können sich ändern. Die Anwendung benötigt deshalb eigene, langlebigere Verträge zwischen Integration, Datenkern und Präsentation. Ein Backend- oder FOM-Wechsel soll den zugehörigen Adapter betreffen und sich nicht durch alle GUI-Modelle fortsetzen.

Mehrere Quellen sollen künftig dieselbe fachliche Ansicht beliefern können. Datenobjekt und Anzeigeobjekt sind daher keine 1:1-Beziehung. Entitäten, Wetter und Kommunikation besitzen unterschiedliche Daten- und Lebenszyklen. Zustandsänderungen, einzelne Ereignisse und Medienströme benötigen jeweils passende Verträge.

Die Anforderungen mit Begründung, Umsetzungsstand und Prüfnachweis stehen in [REQUIREMENTS.md](REQUIREMENTS.md). Die Entscheidung für Qt-Plugins ist in [ADR 0002](adr/0002-qt-plugins-events.md), die heutige Benennung und Thread-Aufteilung in [ADR 0003](adr/0003-session-control-event-channels.md) festgehalten.

## Implementierte Bibliotheken und Verantwortung

| Bibliothek / Ziel | Verantwortung | Erlaubte Abhängigkeiten |
|---|---|---|
| `sim::types` | Eigene Quellen-IDs, Epoch und Sequenztypen | C++17-Standardbibliothek |
| `sim::source_api` | Eigene Werte und Interfaces für Ereignissenke, Session und Factory | `sim::types` |
| `sim::qt_plugin_api` | Registrierung des eigenen Factory-Interfaces bei Qt | `sim::source_api`, QtCore |
| `sim::qt_runtime` | `PluginCatalog`, `BackendSessionController` und interne `QueuedEventChannel`-Objekte | Eigene Verträge, QtCore; Qt-Plugin-Registrierung privat |
| `sim::motion_runtime` | Typisierter Bewegungsport, Zustellung und Datenabschluss an einer regulären Session | `sim::qt_runtime`, `sim::entities`; keine SEN-Abhängigkeit |
| `sim::qt_support` | Gemeinsame fachneutrale Kanalmechanik | QtCore |
| `sim::qt_presentation` | Eigene Workspace-Ansichten auf Qt-Modellrollen abbilden | Eigene Präsentationsverträge, QtCore; keine Backend-/Application-Abhängigkeit |
| `sim_backend_test` | Ladbare Testquelle mit eigener Session und einem Datenquellen-Thread | Eigene Verträge, QtCore, C++-Threads |
| `sim-backend-probe` | Headless-Anwendung zur Beobachtung des Ablaufs | `sim::qt_runtime`; kein Link gegen die konkrete Testquelle |

![Implementierte Bibliotheksgrenzen](architecture/diagrams/13_qt_packages.svg)

Die Anwendung lädt ein konkretes Backend zur Laufzeit. `sim::qt_runtime` bleibt der Name der technischen Bibliothek; der öffentliche Controller darin steuert genau eine Backend-Session. Architekturgrenzen und Threadgrenzen sind getrennte Entscheidungen.

## Ergänzter Fachpfad seit 0.4.0

`sim::entities`, `sim::state`, `sim::application` und `sim::presentation_api` implementieren eigene Bewegungsbeobachtungen, Quellenbeiträge, feldweise Auswahl und eigene Ansichten. Zwei skriptgesteuerte Testquellen liefern an dieselbe Entität. Der Kern erzeugt keine Threads und ist ohne Qt-SDK baubar.

Seit 0.7.0 verbindet [sim::motion_runtime](MOTION_RUNTIME.md) den fachlichen Port mit regulären Qt-Backend-Sessions. Die bisherigen Einzelproben bleiben erhalten. Der technische `BackendEvent`-Typ bleibt auf Status und Diagnosen begrenzt. [MOTION_CORE.md](MOTION_CORE.md) beschreibt den Fachvertrag und dessen Grenzen.

## Gemeinsame Zustandsmechanik seit 0.5.0

Eigene Feldschemas erzeugen normale C++17-Verträge und Standardprojektionen. Quellenlebensdauer und Änderungsverarbeitung sind gemeinsam implementiert; Einzelupdates betreffen nur die zugeordnete Entität. Eine zweite Familie mit Lichtern, Fahrwerk, Text und Zahlen prüft die Erweiterbarkeit. Die Quellen-/Präsentationsgrenze bleibt erhalten. [SCALING.md](SCALING.md) erklärt Autorenworkflow, Ablauf, Kosten und SDK-Umstellung; [ADR 0005](adr/0005-schema-scaling.md) begründet die Entscheidung.

## Drei Aufgaben, drei klar benannte Bausteine

**`PluginCatalog`** liest Metadaten, prüft den Anwendungskontrakt und verwaltet geladene Plugin-Bibliotheken. Qt übernimmt mit `QPluginLoader` das technische Laden. Die Auswahl eines fachlich passenden Produktplugins ist noch nicht implementiert.

**`BackendSessionController`** ist die Backend-Session-Steuerung. Sie nimmt `start()` und `stop()` entgegen, besitzt einen Session-Ausführungsthread und stellt `events_ready` sowie `finished` im Thread der Steuerung bereit. Sie enthält keine Fachaggregation und keine GUI-Modelle.

**`QueuedEventChannel`** ist ein gerichteter, gepufferter Ereigniskanal mit genau einem Zustellziel. Er übernimmt eigene Wertnachrichten, begrenzt die Queue und plant die Zustellung im Thread des Zielobjekts ein. Er erzeugt keinen Thread. Die fachliche beziehungsweise technische Nachrichtenprüfung gehört zum Empfänger, nicht zum Kanal.

> Die Datenquelle veröffentlicht eigene Wertnachrichten über einen gepufferten Ereigniskanal. Der Session-Ausführungsthread prüft diese Nachrichten. Ein zweiter Ereigniskanal stellt die akzeptierten Nachrichten im Thread der Backend-Steuerung bereit.

Der erste Kanal heißt `source_events`, der zweite `application_events`. Beide transportieren aktuell ausschließlich `SourceStatus` und `Diagnostic`. Es handelt sich noch nicht um den fachlichen Datenpfad für Flugzeuge, Wetter oder Funksprüche.

Die vollständigen Schritte mit Objektbesitz und Ausführungskontext stehen in [WORKFLOWS.md](WORKFLOWS.md); die verbindlichen Thread- und Stop-Regeln in [THREADING.md](THREADING.md).

## Eigene Schnittstellen trotz Qt-Plugins

Qt kennt unser fachliches Modell nicht. `IBackendFactory` und `IBackendSession` bleiben eigene C++-Interfaces. `Q_DECLARE_INTERFACE` macht die Factory für `qobject_cast` zugänglich; es ersetzt den Vertrag nicht. Das Qt-Wurzelobjekt ist die Factory, die Session ist ein davon getrenntes C++-Objekt.

Das Wurzelobjekt lebt beim Catalog. `descriptor()` läuft dort. Die ausdrücklich zustandslose/reentrante `create()`-Methode wird im Session-Ausführungsthread aufgerufen und darf keine QObject-Zustände der Factory verwenden. Alle veränderlichen Session-Zustände gehören der jeweiligen Session. Mehrere Controller dürfen dieselbe geladene Factory verwenden.

Qt-/SEN-freie Schnittstellen bedeuten keine compilerunabhängige ABI. Anwendung und Plugins benötigen kompatible Compiler-, Standardbibliotheks- und Qt-Konfigurationen. `IID` und `contractVersion` versionieren unser virtuelles Plugin-Interface. Seit 0.3.0 heißt die öffentliche Host-Klasse `BackendSessionController`; die Plugin-Interfaces selbst bleiben Version 1. Siehe [Migration](MIGRATION-0.3.md).

## Bibliothekslebensdauer

Der Catalog hält geladene Plugins nach kanonischem Dateipfad. Jeder Controller hält zusätzlich eine Bibliotheksreferenz, bis Session-Zerstörung und Thread-Join abgeschlossen sind. Das Qt-Wurzelobjekt wird durch den Loader verwaltet und nicht manuell gelöscht.

Das ist eine Lebensdauergarantie, keine Zusage für Hot-Replacement oder tatsächliches Entladen: Qt setzt standardmäßig `PreventUnloadHint`. Ein separates Verfahren für Updates laufender Bibliotheken gehört nicht zum aktuellen Umfang.

## Grenze zum Datenkern und zur späteren GUI

SEN-Proxies, FOM-Klassen und geliehene Busreferenzen bleiben im Integrationsadapter. Er liest sie im erlaubten Backend-Kontext und übersetzt sie in eigene fachliche Werte. Der Bewegungsdatenkern ordnet Beiträge bereits ausdrücklich eigenen EntityIds zu und aggregiert Felder. Allgemeine Korrelation und weitere Fachbereiche folgen später.

Der eigene Präsentationsvertrag bietet bereits aufbereitete Bewegungsansichten und Änderungsbenachrichtigungen an. Benutzerabsichten folgen später. Der Qt-Präsentationsadapter überträgt diese in GUI-Modelle im GUI-Thread. QML bekommt weder Backend-Sessions noch SEN-Objekte. Benutzerbefehle durchlaufen dieselben architektonischen Grenzen in Gegenrichtung, mit eigenen typisierten Auftrags- und Ergebnisverträgen.

Der lokale Katalog, Beobachtungs-/Planungsansichten und SEN-Testmodell-Discovery sind implementiert; die SEN-Basis ist bis 4e bestätigt. Die Qt-Präsentationsprobe verbindet Testbackend und Katalog über den Fachkern mit dem eigenen Modell. Weitere Fachpfade, Produkt-FOM-Discovery und sichtbares QML bleiben geplant.

## Technische Referenzen

- [Qt 6.11: QThread und Worker-Objekte](https://doc.qt.io/qt-6.11/qthread.html)
- [Qt 6.11: Threads und QObjects](https://doc.qt.io/qt-6.11/threads-qobject.html)
- [Qt 6.11: QPluginLoader](https://doc.qt.io/qt-6.11/qpluginloader.html)

Die Online-Dokumentation der Versionslinie kann einen neueren Patchstand anzeigen. Gebaut und geprüft wird weiterhin gegen Qt 6.11.2. Die projektspezifischen Verträge ergeben sich aus unserem Code und den folgenden Ablaufbeschreibungen.

## Eingebettete SEN-Referenzintegration seit 0.6.1

[SEN_INTEGRATION.md](SEN_INTEGRATION.md), [SEN_MULTIBUS.md](SEN_MULTIBUS.md) und [MOTION_RUNTIME.md](MOTION_RUNTIME.md) beschreiben die vom Benutzer bestätigte SEN-Testmodellbasis bis 4e. [QT_PRESENTATION.md](QT_PRESENTATION.md) ergänzt seit 0.8.0 das eigene Qt-Modell. Die gemeinsame Kanalmechanik liegt in sim::qt_support; keine Fachbibliothek hängt dadurch von Qt ab. Produkt-FOM-Abbildung und Steuerung benötigen weiterhin die fehlenden SE-Unterlagen.
