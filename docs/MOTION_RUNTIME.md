# Typisierter Bewegungsport an der gemeinsamen Session-Steuerung

Stand 10.12.2026, Teilschritt 4e (eingeführt in 0.7.0). Der Benutzer bestätigt alle Tests einschließlich sen-session-integration für 1359bf7. Die Agentensitzung hat den SEN-Ziellauf nicht selbst ausgeführt. Seit 0.8.0 verwendet die Runtime sim::qt_support und kann mit dem [Qt-Präsentationsadapter](QT_PRESENTATION.md) verbunden werden. Produkt-/FOM-Bindings liegen weiterhin nicht vor.

## Anforderung und Bibliotheksgrenzen

Die bisherige BackendSessionController-Strecke transportiert Quellenstatus und Diagnosen. Die SEN-Fixtures lieferten Bewegung über einen separaten endlichen Testport. Für eine Anwendung brauchen beide Pfade dieselbe Session-Lebensdauer, während Fachwerte und technische Meldungen eigene typisierte Ports behalten.

| Baustein | Verantwortung |
|---|---|
| sim::source_api | Neutraler Factory-/Session-Vertrag, Status und Diagnose. Kennt keine Bewegungswerte. |
| sim::entities | Eigene MotionFeedEvent-Werte, IMotionFeedSink und optionale IMotionFeedSource-Fähigkeit. Keine Qt-/SEN-Typen. |
| sim::qt_runtime | PluginCatalog und generische BackendSessionController. Optionales SessionSetup nach create und vor start. |
| sim::motion_runtime | MotionSessionController: Port binden, begrenzt puffern, im Owner-Thread zustellen und vor finished vollständig abschließen. |
| sim::application | Identität, Quellenzuordnung, fachliche Werteprüfung, Projektion und getrennte Planung. Keine Qt-/SEN-Abhängigkeit. |

MotionSessionController enthält eine generische BackendSessionController und einen zusätzlichen Bewegungskanal. Er erzeugt keinen weiteren Session-Ausführungsthread. Der Bewegungskanal verwendet die gemeinsame TypedQueuedEventChannel-Mechanik aus sim::qt_support; er erzeugt ebenfalls keinen Thread. Die Controller und der konsumierende Anwendungskern bleiben in ihrem erzeugenden Anwendungsthread. Der Qt-Präsentationsadapter erhält die aufbereiteten eigenen Ansichten, keine Session und keine SEN-Objekte.

## Warum eine optionale Session-Fähigkeit?

Qt lädt und prüft weiterhin die Factory über QPluginLoader und das bestehende Factory-IID. IBackendFactory und IBackendSession erhalten keine neuen virtuellen Methoden. Eine Session kann zusätzlich IMotionFeedSource implementieren. Deren bind_motion_sink bindet einmalig einen eigenen threadfähigen Sink, bevor die Session ihre Schreiber startet.

Die generische Steuerung bietet dafür einen optionalen SessionSetup-Aufruf. Er läuft nach create und vor start im Session-Ausführungsthread. MotionSessionController prüft dort die tatsächliche C++-Fähigkeit per dynamic_cast und bindet den Port. Eine fehlende Fähigkeit führt asynchron zu Failed und geordnetem Shutdown. Eine Capability-Zeichenfolge in Metadaten ersetzt diese Prüfung nicht. Andere Fachbereiche können eigene Fähigkeiten und Verdrahtungen ergänzen, ohne BackendEvent in eine universelle Nutzdaten-Nachricht umzubauen. Neue Bewegungsfelder benötigen keinen neuen Runtime-Port.

Das ist eine C++-SDK-Grenze: Compiler, Standardbibliothek und Qt-Konfiguration müssen zusammenpassen; RTTI ist für diese Fähigkeitsprüfung erforderlich. Die Interface-Typinformation bleibt bei ELF-Plugins auch mit ansonsten versteckten Symbolen sichtbar. Es wird keine compilerunabhängige ABI zugesagt. Die Factory-IID und Vertragsversion bleiben 1; inkompatible Änderungen eines Fachinterfaces benötigen eine ausdrückliche SDK-/Vertragsmigration.

Das aktuelle SDK hat Version 0.8.0. Verbraucher und Plugins neu bauen und find_package(SimBackend 0.8 CONFIG REQUIRED) verwenden. Der zweiparametrige start-Aufruf bleibt verfügbar. Qt bleibt 6.11.2, SEN bleibt 0.7.1. Die Kerninstallation ohne Qt exportiert die Fachwerte, aber keine Qt-Runtimes oder Qt-Modelle.

## Ablauf, Datenbesitz und Abschluss

1. Im Anwendungsthread entstehen PluginCatalog, MotionSessionController und der konsumierende Datenkern. start lädt die Factory und reiht den Startauftrag ein.
2. Der Session-Ausführungsthread erzeugt die Session, führt SessionSetup aus und ruft start auf. Die optionale Portbindung liest keine GUI-/QObject-Zustände der Factory. Auch stop vor start oder nach einem gescheiterten Setup muss zulässig sein.
3. Die Backend-Schreiber veröffentlichen eigene Bewegungswerte über IMotionFeedSink. Der Kanal kopiert beziehungsweise verschiebt eigene Werte und stellt sie im Anwendungsthread zu. Quellenstatus/Diagnosen durchlaufen weiterhin den generischen Statuspfad. Die technische Session-ID ist keine Bus-/Entitätskennung.
4. Die Anwendung ordnet Quellenobjekte ausdrücklich eigenen Entitäten zu und aktualisiert MotionApplication/MotionWorkspace. Die Runtime trifft keine fachliche Korrelation, Feldauswahl, Autoritätsentscheidung oder Einheitenumrechnung. Signalhandler dürfen keine Exceptions nach Qt entweichen lassen.
5. Beim Ende stoppt/joint die generische Steuerung alle Session-Schreiber und zerstört die Session. Ihr finished bedeutet noch nicht, dass der getrennte Bewegungskanal leer ist. Der Session-Ausführungsthread selbst bleibt bis zur Controller-Zerstörung bestehen.
6. Die Motion-Runtime schließt den Bewegungskanal und übernimmt alle akzeptierten Restwerte. Sie liefert diese vor ihrem eigenen finished aus. Noch bekannte offene Bewegungsquellen enden mit MotionSourceLost; die Anwendung erhält ihre letzten Werte als veraltet. Bereits gemeldete Quellenenden werden nicht doppelt erzeugt. Eine verspätete ältere Epoch ersetzt den aktuellen Abschlusskontext nicht.
7. Erst danach folgen ein konsistenter terminaler Backendstatus und genau einmal das eigene finished. Nach diesem Signal folgen keine weiteren Daten- oder Statussignale dieses Controllers. Es bestätigt die Reihenfolge der Zustellung im Owner-Thread, keine beliebigen nachgelagerten asynchronen Verarbeitungsschritte.

![Session, typisierter Port und geordneter Abschluss](architecture/diagrams/24_motion_session.svg)

Die normale Zustellung verwendet das 64er-Budget. Der abschließende Drain übernimmt die verbliebene begrenzte Queue in einen Abschlussbatch; er ist von diesem normalen Budget ausgenommen. Die konfigurierbare Kapazität begrenzt Nachrichtenanzahl, nicht Byte-Größe oder nachgelagerte GUI-Arbeit. stop ist asynchron. Ein unmittelbarer Destruktor verwirft Restdaten und wartet auf die Session-Bereinigung; er ist ein Abbruch, keine Abschlusszustellung.

Ein abgewiesenes publish wird unabhängig vom Qt-Callback atomar vermerkt. Bei Überlast verwirft die gemeinsame Kanalmechanik ihren Puffer und schließt den Kanal; dafür wird keine vollständige Datenzustellung zugesagt. Überlast bleibt ein Failed-Abschluss, selbst wenn der generische Abschluss früher als der Überlast-Callback eintrifft. Schon bekannte offene Quellen werden dennoch geschlossen. Ein Quellenende bedeutet Ende der Datenversorgung und keine fachliche Flugzeuglöschung. Bei direkter Zerstörung des Controllers aus einem letzten Daten-Callback verhindert ein QPointer weitere Zugriffe.

## Testbackend und SEN-Testsession

sim_motion_test ist eine reguläre Qt-Factory mit einer C++-Session, die IMotionFeedSource implementiert. Ein eigener Quellen-Thread liefert 70 Beobachtungen. Die Probe verbindet den Datenkern und eine unabhängige Planung: zuletzt beobachtet 1.570 m, nach Ende veraltet, geplant weiterhin 1.200 m.

motion-session-contract prüft normales Ende, Rückstau über mehrere Batches, fehlendes explizites Quellenende, frühen Stop, Startfehler nach ersten Werten, Überlast, ein Backend ohne Bewegungsfähigkeit und direkte Zerstörung während der letzten Zustellung. Die Ausführung verwendet echte geladene Qt-Module und echte Threads; sie benötigt kein SEN.

sim_sen_session_plugin stellt zusätzlich die bestehende endliche SEN-Fixture hinter dieselbe reguläre Factory-/Session-Grenze. sim-sen-session-probe konsumiert ihre zwei Busse über MotionSessionController und prüft dieselben fachlichen Erwartungen wie die bestätigte Mehrbusbasis. Der Host ist gegen keine SEN-, Fixture- oder konkrete Pluginbibliothek gelinkt. Der Benutzer hat sen-session-integration für 1359bf7 bestätigt.

Die endliche SEN-Session beendet ihren Worker nach fester virtueller Schrittzahl; stop joint diesen endlichen Ablauf. Das ersetzt keine kooperative Stopplogik für eine dauerhafte reale SE. Produkt-FOM-Abbildung, Live-Verbindung, Wiederanbindung und Schreiboperationen folgen separat. Die beiden direkten SEN-Fixturetests bleiben als Regressionstests erhalten.

## Ausführen

Normaler Qt-Dev-Container, ohne SEN:

~~~bash
bash scripts/build.sh gcc12-debug
./build/gcc12-debug/bin/sim-motion-session-probe \
  ./build/gcc12-debug/plugins/libsim_motion_test.so \
  ./build/gcc12-debug/plugins/libsim_backend_test.so
~~~

Im bestehenden SEN-Dev-Container zusätzlich:

~~~bash
bash scripts/build.sh gcc12-sen-debug
ctest --preset gcc12-sen-debug -R '^sen-session-integration$' --output-on-failure
~~~

Die SEN-SDK muss dafür nicht neu gebaut werden. Die neue Integration verwendet ausschließlich das vorhandene eigene Testmodell; aus ihr werden keine Regeln für die noch unbekannten Produkt-FOMs abgeleitet.
