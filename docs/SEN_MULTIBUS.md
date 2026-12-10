# SEN-Mehrbusbetrieb und getrennte Quellenlebensdauer

Stand 10.12.2026, Teilschritt 4d. Der Benutzer hat alle Einbus-/Mehrbustests dieses Stands (1b1aab6) bestätigt. Die Agentensitzung hat diese Zieltests nicht selbst ausgeführt. Die neue [reguläre SEN-Testsession aus 4e](MOTION_RUNTIME.md) verwendet denselben Testkern hinter der gemeinsamen Session-Steuerung und benötigt einen weiteren Ziellauf. Produkt-/FOM-Bindings liegen weiterhin nicht vor.

## Anforderung und Zuordnung

Ein SE-Projekt kann mehrere Busse bereitstellen. Das Ende einer Datenversorgung darf weder die Beiträge anderer Busse löschen noch deren Empfang beenden. Busadresse, eigene Quellenkennung, technische Objektbindung und fachliche Identität sind unterschiedliche Begriffe.

Die Probe verwendet einen TestKernel mit zwei Produzenten in SEN-Gruppe 2 und zwei Readern in Gruppe 3. Jeder Reader besitzt seine eigene ReaderConfig, Subscription, Generationsverwaltung und Nachrichtensequenz. Beide Produzenten erzeugen die Namen first und second. Die Werte unterscheiden sich bewusst:

| Quelle | Busadresse | Eigene Quellenkennung | Letzte Beobachtung | Planung |
|---|---|---|---|---|
| A | local.sim_primary | sen-demo-primary | 1.800 m / 95 Grad / 210 m/s | 1.200 m |
| B | local.sim_secondary | sen-demo-secondary | 2.800 m / 195 Grad / 110 m/s | 2.200 m |

Epoch ist für beide Quellen 1; jede Quelle führt ihre Sequenzen unabhängig. SourceObjectKey enthält Quellenkennung, Epoch, opake Objektkennung und Bindungsgeneration. Gleiche Objektnamen erzeugen keine Korrelation.

ProbeReceiver ordnet die Quellenobjekte ausdrücklich zwei eigenen Testentitäten zu. Diese endliche Testkonfiguration ist keine allgemeine Regel Bus gleich Entität. Produktiv kann ein Bus viele Entitäten beschreiben; eine Entität kann Beiträge verschiedener Busse erhalten. Dafür bleiben die eigenen fachlichen Zuordnungsregeln maßgeblich.

## Ablauf und Threadgrenze

1. Das Qt-Testplugin ruft die Mehrbus-Fixture im vorhandenen Testworker auf. Die zweite Testquelle beginnt sechs virtuelle Zyklen später, damit ihr Lebenszyklus den Verlust der ersten Quelle überlappt.
2. Beide Reader entdecken über ihren jeweiligen Bus echte SEN-Testobjekte und übertragen ausschließlich eigene MotionFeedEvent-Werte. Derselbe gepufferte Kanal stellt sie im Qt-Anwendungsthread zu. Die Reihenfolge zwischen verschiedenen Quellen ist nicht als globale fachliche Reihenfolge definiert.
3. Nach acht virtuellen Schritten setzt der Testworker nur stop_requested in der privaten ReaderControl von A. Er löst weder Subscription noch Callback-Guards selbst und greift nicht auf native SEN-Objekte zu.
4. Reader A verarbeitet das Signal in seinem nächsten SEN-Zyklus. Er meldet seine Subscription mit release(false) ab, löst Guards, leert seine geliehenen Referenzen und veröffentlicht genau einmal MotionSourceLost für A. Danach liefert dieser Reader keine weiteren Ereignisse. Der Produzent und der andere Bus müssen dafür nicht beendet werden.
5. Die Anwendung erhält A mit veralteten letzten Werten; B bleibt verfügbar. B liefert anschließend weitere Entdeckungen, Änderungen und eine echte Entfernung. Der Testempfänger wartet auf das Ende aller erwarteten Quellen; er beendet die Qt-Ereignisschleife nicht beim ersten Quellenverlust.
6. Beim vollständigen Kernel-Shutdown löst auch Reader B seine Subscription. Die Fixture meldet danach nur noch den Quellenverlust von B. Erst nach allen Quellenenden, Worker-Join und Kanal-Schließen darf das QObject-Zustellziel verfallen.

## Ausführen

Im bestehenden SEN-Dev-Container, ohne SEN-SDK-Neubau:

~~~bash
bash scripts/build.sh gcc12-sen-debug
~~~

Das Preset führt sen-motion-integration und sen-multibus-integration aus. Der native sen-probe-contract läuft auch ohne Qt/SEN. Die Mehrbusprobe meldet bei Erfolg PASS: embedded SEN multibus isolation/source loss.

Gezielt nach dem Übersetzen:

~~~bash
ctest --preset gcc12-sen-debug -R '^sen-(motion|multibus)-integration$' --output-on-failure
~~~

## Sequenz und Quellenende

![Mehrbusablauf mit unabhängigem Quellenverlust](architecture/diagrams/23_sen_multibus.svg)

ReaderControl lebt länger als Reader und Kernel. stopped bestätigt Abmeldung und Veröffentlichung des Quellenverlusts, weder Qt-Zustellung noch Thread-Ende. Die inaktive Komponente bleibt bis zum Kernel-Shutdown im SEN-execLoop. Wiederanbindung benötigt einen neuen Quellenkontext. Die Steuerung nutzt nur atomare Signale; Qt empfängt Werte weiterhin ereignisgesteuert, ohne öffentliches poll-API.

MotionSourceLost beschreibt das Ende unserer Datenversorgung. In dieser Probe wird es durch das gezielte Abmelden eines Readers ausgelöst. Es behauptet weder die Löschung des Flugzeugs noch einen nachgewiesenen Netzwerkfehler. Quellenverlust und echte Objektentfernung bleiben unterschiedliche Ereignisse.

## Grenzen und Nachweise

Die Bibliotheken aus 4c bleiben getrennt. sim_sen_demo_adapter enthält nur den lesenden Reader. sim_sen_demo_fixture enthält Stimulation und Kernel-Ablauf; sim_sen_demo_model das gemeinsame private Testprotokoll. Das zusätzliche sim_sen_multibus_plugin verwendet denselben endlichen IMotionFixture-Port und dieselbe Qt-Test-IID. Es gibt keine neue produktive Plugin-Schnittstelle. Der Qt-Host ist weiterhin gegen keine SEN-/Modell-/Fixture-Bibliothek gelinkt.

Der neue sen-probe-contract läuft ohne Qt und SEN. Er spielt eigene Wertnachrichten mit absichtlich gleichen opaken Objektkennungen, Epochs und Sequenzen aus zwei Quellen ein. Er prüft unabhängige Zuordnung, veraltete/verfügbare Zwischenzustände, weitere Lieferung von B, beide Planungen, endgültiges Ende und Zurückweisen verspäteter Nachrichten von A. Ein fachlich gültiger, aber vom falschen Bus übernommener Endwert wird gezielt als Fehler erkannt. Die echte SEN-Probe legt numerische SEN-Objektkennungen dagegen nicht selbst fest.

Die 4b-/4c-/4d-Zielläufe sind durch den Benutzer bestätigt. Ihre Nachweise gelten nicht automatisch für die neue reguläre Session-Anbindung aus 4e. Netzwerktransport, Verbindung zur tatsächlichen fremdverantworteten SE, Produkt-FOM-Abbildung und Steueroperationen folgen mit den benötigten Unterlagen und Entscheidungen.
