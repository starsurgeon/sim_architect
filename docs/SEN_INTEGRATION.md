# SEN aus Quellcode und eingebettete Integration

Stand 10.12.2026. Dieser Schritt bereitet die technische SEN-Anbindung vor. Die angepassten Produkt-FOMs, deren Bindings sowie Bus-/Verbindungskonfiguration der tatsächlichen SE liegen noch nicht vor. Das folgende Testmodell ersetzt diese Schnittstelle nicht.

## Teilschritt 4a SDK bereitstellen

SEN wird aus dem öffentlichen Tag 0.7.1 gebaut. Der Helfer scripts/build_sen.py prüft zusätzlich den Commit 076df0d2b59369423b357a2d504850962b1320df und unveränderte Quellen. Ein verschobener Tag oder lokal veränderte Quellen werden abgewiesen. Das Upstream-Conan-2-Rezept bleibt unverändert. Wir pflegen kein zweites SEN-Rezept.

Das eigene Profil conan/sen-gcc12 beschreibt Debian/Linux x86_64, GCC 12, C++17 und libstdc++11. Die Host-SDK wird mit Debug gebaut; Buildwerkzeuge erhalten Release. Der Modus basic enthält in SEN 0.7.1 shell, term und den Netzwerktransport ether; die Web-Komponenten werden nicht gebaut. Die fertige SDK wird vom privaten Conan-Cache getrennt kopiert und mit sen --version geprüft. Der Container wiederholt diesen Starttest ohne den Builder-Cache.

Der Quellstand ist festgelegt. Die Abhängigkeitsrezepte und der Conan-2-Versionsbereich sind noch nicht durch einen vollständigen Conan-Lockfile eingefroren; der Build ist daher kein bitweise reproduzierbarer Release-Build. Nach einem erfolgreichen Zielbuild kann dessen Abhängigkeitsauflösung als Basis für die spätere CI-Festlegung dienen.

Im bestehenden Projektverzeichnis in der normalen WSL-Sitzung:

~~~bash
docker compose -f compose.yaml -f compose.sen.yaml build backend-dev
docker compose -f compose.yaml -f compose.sen.yaml run --rm backend-dev \
  bash -lc 'LD_LIBRARY_PATH="$SIM_SEN_PREFIX/lib" "$SIM_SEN_PREFIX/bin/sen" --version'
~~~

Die normale compose.yaml wählt weiterhin das Ziel development für Qt und Datenkern. compose.sen.yaml ergänzt development-sen mit SEN unter /opt/sen/0.7.1. Für VS Code kann im bestehenden .devcontainer/devcontainer.json unter build das Feld target auf development-sen gesetzt und der Container neu gebaut werden. Qt und SEN liegen dann im selben Entwicklungscontainer; der Quellcode bleibt unter /workspace.

Alternativ im Debian-12-Container mit den in der Dockerdatei aufgeführten Werkzeugen:

~~~bash
python3 scripts/build_sen.py --prefix /opt/sen/0.7.1 \
  --work-dir /tmp/sim-sen-build --jobs 2
~~~

Der Präfix muss beschreibbar sein. Ein bereits vorhandener Präfix wird nur bei passendem Marker wiederverwendet; fremde Installationen werden nicht überschrieben. Nach einem fehlgeschlagenen Kopiervorgang bleibt ein Verzeichnis mit dem Suffix .partial zur Diagnose liegen. Es wird nicht automatisch gelöscht. Der SDK-Helfer ist für den vereinbarten Linux-x86_64-Build vorgesehen, nicht für einen nativen Windows-/MinGW-Build.

## Stand der Nachweise

Die sechs unabhängigen Python-Prüfungen testen die Auswahl des genauen Hostpakets, fehlende/mehrdeutige Pakete, veränderte Quellen, Weitergabe von Buildfehlern, die expliziten Host-/Buildprofile und fehlendes make vor dem ersten Download oder Conan-Aufruf. Sie bauen SEN nicht.

Nach Teilschritt 4a bestehen nativ unter Windows alle 20 CTest-Suiten einschließlich Setup und echter Qt-Pretty-Printer. Die zusammengeführte Compose-Konfiguration wird von docker compose config --quiet akzeptiert; dafür wurde keine Docker-Engine gestartet.

Die Agentensitzung kann die WSL-/Docker-Engine bislang nicht ausführen. Deshalb ist der vollständige Debian-/SEN-Build hier noch offen. Das öffentliche Repository wurde am Tag 0.7.1 ausgecheckt; Rezept, GCC-Profil und Embedding-/Subscription-APIs wurden direkt im Quellcode geprüft.

## Teilschritt 4b Eingebettete Referenzintegration

Der Quellstand 0.6.1 enthält ein kleines eigenes SEN-Testmodell mit Höhe MSL, Kurs über Grund und Geschwindigkeit über Grund. Es ist kein NETN-Modell. Der echte SEN-Codegenerator erzeugt dessen C++-Bindings im Buildordner. Die Referenzintegration verwendet sen::kernel::TestKernel und virtuelle Testzeit; sie startet keinen externen SEN-Prozess und benutzt keine WebSocket-Verbindung.

Das Plugin wird mit QPluginLoader geladen. Die Qt-Registrierung liegt getrennt vom eigenen C++-Interface IMotionFixture. Die Probe ist nicht gegen die Pluginbibliothek oder SEN gelinkt. Der Loader bleibt bis nach dem Ende des Testworkers erhalten; PreventUnloadHint verhindert zusätzlich das Entladen generierter Metadaten während der Prozesslebensdauer. Die zustandslose run-Methode verwendet keinen QObject-Zustand und läuft im Worker. Gewöhnliche direkte Methoden wechseln den Thread weiterhin nicht automatisch.

| Baustein | Verantwortung | Grenze |
|---|---|---|
| MotionFeed.hpp | Eigene Meldungen für Quellen-/Objektlebensdauer und Beobachtung | Keine Qt-/SEN-Typen |
| sim_sen_demo_adapter | SEN-Testmodell, Subscription, Callback-Guards und Abbildung | SEN-/generierte Header und geliehene Objektzeiger ausschließlich privat |
| sim_sen_demo_plugin | Qt-Pluginregistrierung und Aufruf des endlichen Testlaufs | Eigene Test-IID; kein produktiver Backend-Vertrag |
| TypedQueuedEventChannel | Gemeinsame begrenzte Zustellung eigener Werttypen | Interne Mechanik; kein eigener Thread und keine Inhaltsprüfung |
| sim-sen-motion-probe | Explizite Testzuordnung, Anwendungskern und Ergebnisprüfung | Kennt nur eigene Fachdaten und das eigene Testinterface |

Der bestehende technische QueuedEventChannel ist nun ein Alias derselben typisierten Mechanik für Status/Diagnosen. Kapazität, Zustellbudget, Überlast, Schließen und Mutex-Grenzen bleiben erhalten. Die bestehenden Backend-Vertragstests prüfen diesen Pfad weiter. Der fachliche Feed ist getrennt von BackendEvent; Flugzeugdaten werden nicht als Diagnose oder universelle Schlüssel-Wert-Nachricht kodiert.

### Ablauf des Testlaufs

1. Im Qt-Hauptthread entstehen Anwendungskern, Workspace, eigene Identität und der Ereigniskanal mit einem dort lebenden QObject als Zustellziel. Die Testplanung beträgt 1.200 m.
2. Der Testworker ruft das eigene Plugininterface auf. Innerhalb des Prozesses entstehen SEN-TestKernel und SEN-Komponente. Nur der Worker steuert die virtuelle Testzeit; Qt benötigt dafür keine Poll-Schleife.
3. Die SEN-Komponente registriert den Testtyp und abonniert den lokalen Testbus, bevor ein Testobjekt erscheint. Discovery, Property-Callbacks und geliehene SEN-Zeiger bleiben in ihrem SEN-Ausführungskontext.
4. Beim Entdecken erhält das Quellenobjekt einen eigenen SourceObjectKey aus konfigurierter Quellenkennung, Epoch, opaker SEN-Objektkennung und Generation. Die Generation steigt bei erneuter Entdeckung derselben technischen Kennung. Ein Anzeigename erzeugt keine fachliche Korrelation.
5. Property-Callbacks markieren den zugehörigen Datensatz als geändert. Nach der Eingangsverarbeitung kopiert die Komponente pro geändertem Objekt einen vollständigen typisierten Lesestand. Mehrere Feldänderungen desselben Zyklus erzeugen dabei einen Lesestand. Die Zeit stammt vom SEN-Commit in der bei null beginnenden virtuellen Testzeit.
6. publish übernimmt ausschließlich eigene Werte. Der Kanal stellt sie im Qt-Anwendungsthread zu. Erst dort werden begin_source, bind_object, on_motion und remove_object aufgerufen. Die endliche Fixture ordnet zwei nacheinander gelieferte Testobjekte ausdrücklich derselben eigenen Testidentität zu; diese Zuordnung ist keine allgemeine Produktregel.
7. Geprüft werden Discovery, die Änderung von 1.500 auf 1.600 m, eine explizite Objektentfernung und ein zweites Objekt mit zuletzt 1.800 m, 95 Grad Kurs über Grund und 210 m/s Geschwindigkeit über Grund. Planung bleibt getrennt bei 1.200 m.
8. Beim Shutdown trennt unload die Subscription ausdrücklich mit release(false). Die verbleibenden Objekte werden beim Abmelden dadurch nicht als fachlich entfernt gemeldet. Nach dem vollständigen SEN-Shutdown folgt Quellenverlust als eigener Wert. Der Anwendungskern erhält die letzte Beobachtung und markiert sie als veraltet. Der Qt-Thread wartet anschließend auf das Ende des Workers, schließt den Kanal und zerstört erst danach dessen QObject-Zustellziel. Bei Überlast meldet der Kanal den Fehler sichtbar; nach publish=false liefert der Adapter keine weiteren Daten.

![SEN-Referenzintegration und Threadgrenze](architecture/diagrams/22_sen_reference.svg)

### Ausführen und nachweisen

Mit dem zusätzlichen SEN-Container in WSL:

~~~bash
bash scripts/sen-container-check.sh
~~~

Oder in einem bereits gestarteten development-sen-Container:

~~~bash
bash scripts/build.sh gcc12-sen-debug
~~~

Das zusätzliche Preset setzt SIM_BUILD_SEN_INTEGRATION=ON und sucht exakt SEN 0.7.1. Die bisherigen Presets bleiben ohne SEN nutzbar. Es gibt keinen automatischen Download aus CMake. Der CTest sen-motion-integration lädt das echte Plugin; sein Ergebnis ist erst nach einem erfolgreichen vollständigen Lauf ein SEN-Laufzeitnachweis.

Nativ geprüft: 21/21 CTest-Suiten einschließlich 70 geordneter fachlicher Nachrichten über zwei Zustellbudgets, richtigem Zielthread, Überlast und geschlossenem Kontext. Außerdem wurde die offizielle Windows-SDK 0.7.1 anhand der veröffentlichten SHA-256 geprüft; ihr echter Codegenerator erzeugt das Testmodell. CMake konfiguriert die SEN-Ziele und übersetzt die statische Adapterbibliothek einschließlich der generierten Quellen. Die Qt-Probe wird separat übersetzt. Diese API-/Übersetzungsprüfung mischt keine inkompatiblen MSVC-/MinGW-Bibliotheken zu einem Laufzeitnachweis. Ein erfolgreicher SEN-Zieltest war damit noch nicht nachgewiesen; der anschließende Benutzerlauf und seine Korrektur sind unten dokumentiert.

### Was vor einem produktiven SE-Adapter folgt

Der endliche Testport IMotionFixture ist ausdrücklich keine zweite allgemeine Plugin-API. Er isoliert die Referenzprobe vom produktiven BackendSessionController und ersetzt dessen Vertrag nicht. Das normale Test-Backend und seine Factory bleiben unverändert. Für einen produktiven SEN-Adapter müssen Sessionkonfiguration, eigene typisierte Fachports, Fähigkeiten, Stop und Fehler über die reale SE-Schnittstelle konkretisiert werden. Die Entdeckung produktbezogener Mappingplugins und deren Auswahl sind damit noch nicht implementiert.

Die Fixture prüft einen lokalen SEN-Bus innerhalb einer Komponente, keinen Netzwerktransport zwischen zwei Prozessen. Produktionszuordnung mehrerer Busse, Wiederverbindung, Autorität, Zeitkohärenz, Einheitenumrechnung aus euren FOMs und beide Steueraktionen benötigen eigene Tests mit den tatsächlichen Bindings. Keine dieser Regeln wird aus den Testnamen oder Testwerten abgeleitet.

### Buildfehler bei libtool: GNU make fehlt

Am 10.12.2026 scheiterte der vom Benutzer ausgeführte Containerbuild beim Konfigurieren von libtool/2.4.7 mit „Something went wrong bootstrapping makefile fragments“. In der SEN-Buildstufe fehlte GNU make. Conan baut diese transitive Abhängigkeit mit Autotools/Make; Ninja wird für die CMake-Projekte verwendet. Die Dockerdatei installiert make jetzt ausdrücklich in sen-builder und development. Der SDK-Helfer meldet ein fehlendes make vor Downloads oder Builds.

Nach Übernahme der Korrektur im WSL-Projekt den Container erneut bauen und prüfen:

~~~bash
bash scripts/sen-container-check.sh
~~~

Für VS Code den Dev Container neu bauen. Beide Wege verwenden dieselbe korrigierte Dockerdatei. Die sechs Setup-Prüfungen und die Compose-Konfigurationsprüfung bestehen. Der anschließende Benutzerlauf erreicht den echten SEN-Integrationstest; dessen beim Shutdown auftretender Fehler ist im folgenden Abschnitt beschrieben.

### Integrationstest: Quellenverlust ist keine Objektentfernung

Der Benutzerlauf am 10.12.2026 lädt das echte SEN-Testplugin, scheitert jedoch an der abschließenden Lebenszyklusprüfung. Die bisherige Sammelmeldung nannte die verletzte Erwartung nicht einzeln. Die Qt-Meldung zur Locale ist davon unabhängig: Qt wechselt bereits selbst auf C.UTF-8.

Die Prüfung des festgelegten SEN-0.7.1-Quellstands zeigt den Fehler im Adapter: Der Destruktor von Subscription ruft release(true) auf. SEN meldet dabei die noch enthaltenen Objekte über den Removal-Callback ab. Das bisherige subscription_.reset() in unload erzeugte deshalb eine weitere MotionObjectRemoved-Nachricht für das zweite Flugzeug. Der Datenkern entfernte dessen Beobachtung, bevor MotionSourceLost sie als veraltet markieren konnte.

Die Korrektur ruft vor dem Zerstören ausdrücklich release(false) auf. Echte Entfernungen während des Betriebs bleiben unverändert sichtbar. Bei beendetem Quellenzugang bleiben dagegen die letzten Werte erhalten und werden als veraltet markiert. Das ist eine fachliche Unterscheidung; der Integrationstest verlangt weiterhin zwei Entdeckungen, genau eine echte Entfernung, zuletzt 1800 m / 95 Grad / 210 m/s und eine unabhängige Planung mit 1200 m. Einzelne Prüfmeldungen nennen jetzt die fehlende Erwartung und bei Discovery/Removal auch den empfangenen Zähler.

Nach Übernahme der Korrektur im laufenden development-sen-Container neu übersetzen und gezielt prüfen:

~~~bash
cmake --build --preset gcc12-sen-debug
ctest --preset gcc12-sen-debug -R '^sen-motion-integration$' --output-on-failure
~~~

Aus der normalen WSL-Sitzung führt bash scripts/sen-container-check.sh wieder den vollständigen Build und Testsatz aus. Für diese Quellcodekorrektur ist kein SEN-SDK-Neubau nötig. Der erfolgreiche echte SEN-Lauf nach der Korrektur ist noch im Zielcontainer zu bestätigen; die native Übersetzungsprüfung ersetzt ihn nicht.

Quellen: [SEN 0.7.1](https://github.com/airbus/sen/tree/076df0d2b59369423b357a2d504850962b1320df), [Upstream-Conan-Rezept](https://github.com/airbus/sen/blob/076df0d2b59369423b357a2d504850962b1320df/conanfile.py), [Conan-libtool-Rezept](https://github.com/conan-io/conan-center-index/blob/master/recipes/libtool/all/conanfile.py), [SEN-Subscription-Lebenszyklus](https://github.com/airbus/sen/blob/076df0d2b59369423b357a2d504850962b1320df/libs/core/include/sen/core/obj/subscription.h).
