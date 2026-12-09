# SEN aus Quellcode und eingebettete Integration

Stand 09.12.2026. Dieser Schritt bereitet die technische SEN-Anbindung vor. Die angepassten Produkt-FOMs, deren Bindings sowie Bus-/Verbindungskonfiguration der tatsächlichen SE liegen noch nicht vor. Das folgende Testmodell ersetzt diese Schnittstelle nicht.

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

Die fünf unabhängigen Python-Prüfungen testen die Auswahl des genauen Hostpakets, fehlende/mehrdeutige Pakete, veränderte Quellen, Weitergabe von Buildfehlern und die expliziten Host-/Buildprofile. Sie bauen SEN nicht.

Nach Teilschritt 4a bestehen nativ unter Windows alle 20 CTest-Suiten einschließlich Setup und echter Qt-Pretty-Printer. Die zusammengeführte Compose-Konfiguration wird von docker compose config --quiet akzeptiert; dafür wurde keine Docker-Engine gestartet.

Die Agentensitzung kann die WSL-/Docker-Engine bislang nicht ausführen. Deshalb ist der vollständige Debian-/SEN-Build hier noch offen. Das öffentliche Repository wurde am Tag 0.7.1 ausgecheckt; Rezept, GCC-Profil und Embedding-/Subscription-APIs wurden direkt im Quellcode geprüft.

Quellen: [SEN 0.7.1](https://github.com/airbus/sen/tree/076df0d2b59369423b357a2d504850962b1320df), [Upstream-Conan-Rezept](https://github.com/airbus/sen/blob/076df0d2b59369423b357a2d504850962b1320df/conanfile.py).
