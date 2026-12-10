# Review-Leitfaden für Backend und Erweiterungen

Stand 0.7.0. Die Liste unterstützt die gemeinsame Prüfung; tatsächlich ausgeführte Nachweise stehen in [VALIDATION.md](../VALIDATION.md).

| Prüffrage | Erwartung |
|---|---|
| Ist das Modell aus einem Anwendungsfall hergeleitet? | Begriffe, Identität, Regeln und benötigte Operationen sind fachlich begründet; ein Backend-Feld allein reicht nicht. |
| Sind Informationsrollen und Zuständigkeit eindeutig? | Beobachtung, Planung, Zielvorgabe, direkte Zustandssetzung und Auftragsstand sind unterscheidbar. Schreibzuständigkeit folgt nicht aus lesender Priorität. |
| Ist der Umsetzungsstand korrekt? | Geplante Abnahmeszenarien aus USE_CASES.md werden nicht als bereits bestandene Tests ausgegeben. |
| Sind Quellen- und Präsentationsgrenze eingehalten? | Eigene technische Verträge sind Qt-/SEN-frei. Fremde Typen bleiben im Adapter. GUI-Modelle kennen keine Session- oder Busobjekte. |
| Sind Zuständigkeiten klar benannt? | `PluginCatalog` lädt; `BackendSessionController` steuert eine Session; `QueuedEventChannel` puffert und stellt zu; der Empfänger prüft Inhalte. |
| Ist jeder Ausführungskontext beschrieben? | Öffentliche Aufrufe im Thread der Steuerung; Session-Lebenszyklus im Session-Ausführungsthread; Datenempfang im erlaubten Quellenkontext. |
| Ist der Wertbesitz eindeutig? | `publish()` übernimmt eigene Daten. Keine geliehenen Busobjekte oder GUI-Zeiger überqueren die Grenze. |
| Was passiert bei Ablehnung und Überlast? | Der Adapter behandelt `false`; der technische Überlastfall endet sichtbar mit `Failed`. Keine unbeabsichtigte Behauptung verlustfreier Zustellung. |
| Kann die Session kooperativ enden? | Stop beendet alle Datenquellen-Threads ohne Rückfrage an die Steuerung. Zerstörung wartet synchron; kein erzwungener Thread-Abbruch. |
| Bleibt die Bibliothek lange genug geladen? | Referenz bis nach Session-Zerstörung und Thread-Join. Qt-Wurzelobjekt nicht manuell löschen. |
| Welche Kompatibilität wird geändert? | Host-API, Plugin-Vertrag und fachliche Schemata getrennt bewerten; Version und Migration passend aktualisieren. |
| Bleibt der Pflegeaufwand beherrschbar? | Standardfelder im eigenen Schema; getrennte Ansicht; erzeugte Ausgaben konsistent. Fachregeln und Adaptertests bleiben sichtbar. Kein Welt-Scan im Einzelupdate. |
| Sind Erklärung und Nachweise aktuell? | Codekommentare, Abläufe, ADR, UML, HTML/PDF und lokale Links entsprechen dem neuen Stand. Ausgeführte Tests und offene Prüfungen sind benannt. |

Der Bewegungsdatenkern ist separat ohne Qt prüfbar. [MOTION_RUNTIME.md](MOTION_RUNTIME.md) beschreibt seine reguläre Session-Anbindung und den geprüften Qt-Testbackend-Pfad. SEN-Testmodell-Discovery ist bis 4d bestätigt; die zusätzliche SEN-Session-Probe benötigt einen Ziellauf. Produkt-FOM-Abbildung und GUI bleiben offen.
