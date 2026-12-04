# Review des ersten Backend-Schritts

## Absichtlich getroffene Entscheidungen

- Der gemeinsame Quellenvertrag ist ein eigenes C++-API mit Standardbibliothekstypen.
- Die Plugin-Grenze verwendet eine C-Funktionstabelle mit ABI-Version und Strukturgröße. C++-Exceptions und STL-Objekte überqueren sie nicht.
- C ABI und C++-Quellen-API sind getrennte Bibliotheken. Dadurch bleibt der Anwendungskern vom Lader und vom Tabellenlayout unabhängig.
- Der Host lädt einen explizit angegebenen lokalen Bibliothekspfad. Manifest-Discovery und Produktauswahl folgen später.
- Bibliotheken werden gepinnt. Eine Session oder ein späterer Objekt-Handler kann trotzdem regulär beendet werden.
- Callback-Zustellung ist für diesen Vertrag auf poll beschränkt; SEN-eigene Producer müssen später intern gekapselt werden.

## Was beim Teamreview zu prüfen ist

1. Stimmen Namen, Fehlerverhalten und einmaliger Session-Lebenszyklus für die erste Schnittstelle?
2. Sind Kommentare und Lesereihenfolge für eure Junior-Entwickler ausreichend verständlich?
3. Soll der geplante SEN-Client in diesem Prozess bleiben oder benötigt eure konkrete SDK-Kombination später einen getrennten Prozess?
4. Welche lokalen Voraussetzungen soll eine SE-Sitzung für Verbindungsparameter, Credentials und Projektkonfiguration erhalten?

Die ersten beiden Punkte sind in diesem Schritt konkret prüfbar. Die letzten beiden werden mit dem SEN-Adapter konkretisiert. Zugangsdaten gehören nicht in Beispielkonfigurationen oder Quellcode.
