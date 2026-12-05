# ADR 0002 – Qt-Plugins und ereignisgesteuerte Backend-Zustellung

Datum: 05.12.2026. Status: umgesetzt für das technische Backend-Grundgerüst 0.2.

## Ausgangslage

Stand 0.1 verwendete einen eigenen Betriebssystem-Lader, eine C-Funktionstabelle und ein öffentliches poll(). Das vereinfachte eine Qt-freie Konsolenprüfung und legte den Callback-Kontext fest. Die dafür vorausgesetzte unabhängige binäre Plugin-Auslieferung war jedoch keine festgelegte Projektanforderung. Zusätzliche Tabellen, Handle-/String-Regeln und Poll-Steuerung erschwerten das Verständnis.

Das Produkt verwendet Qt ohnehin. Eigene Datenverträge und die Grenze gegenüber wechselnden SEN-/NETN-Modellen bleiben erforderlich; daraus folgt keine Notwendigkeit für einen eigenen Bibliothekslader.

## Entscheidung

- QPluginLoader übernimmt Laden, Qt-Kompatibilitätsprüfung und Zugang zur QObject-Factory.
- Ein eigenes C++17-Factory-Interface bleibt erhalten; Q_DECLARE_INTERFACE liegt in einer separaten Qt-Integrationsbibliothek.
- Quellenverträge und der künftige Datenkern bleiben ohne Qt/SEN.
- BackendRuntime besitzt Session-Thread, zwei begrenzte Mailboxen und asynchrone Zustellung. Ein periodisches öffentliches poll() entfällt.
- Der technische Testadapter verwendet einen echten Producer-Thread. Eine QCoreApplication genügt, Qt Quick wird nicht benötigt.

## Konsequenzen

Es gibt keine Zusage für beliebige Compiler-/STL-Kombinationen. Anwendung und Plugins müssen mit kompatiblen Paketen gebaut werden. Qt wird dynamisch gelinkt. Seit 0.2.1 liefert der Container standardmäßig eine aus offiziellen Quellen gebaute QtCore-SDK; beim optionalen Conan-Weg wird shared=True angefordert. Siehe [Buildwege](../BUILDING.md). Plugin-IID und Vertragsversion müssen zur virtuellen C++-Schnittstelle passen.

Qt lädt Bibliotheken, entscheidet aber weder die fachliche Plugin-Auswahl noch die Thread-Ausführung gewöhnlicher Methoden. Diese Verantwortlichkeiten bleiben explizit in Catalog, Runtime und Adapter.

Überlast wird sichtbar als Failed; nach finished() sind die Producer beendet. Weitere fachliche Feeds benötigen eigene Last-/Stop-/Reihenfolgeverträge.

## Abgrenzung

SEN-Busse, Produkt-FOMs, Entitäts-/Wetter-/Kommunikationsdaten, Szenariokatalog und GUI sind nachfolgende Schritte. Die neue Grundlage behauptet keine bereits vorhandene SEN-/Conan-Paketintegration. Die ursprünglichen UML-Dokumente bleiben historischer Entwurf und werden durch die aktuelle Architektur und Diagramme 13/14 ergänzt.
