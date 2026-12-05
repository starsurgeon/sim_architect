# Review von Backend 0.2

- Eigene Quellenverträge bleiben Qt-/SEN-frei; Q_DECLARE_INTERFACE liegt in einer eigenen Qt-Registrierungsbibliothek.
- Qt lädt die Plugin-Factory; Metadaten und Factory-Interface werden separat geprüft.
- Factory-Methoden sind zustandslos/reentrant; Sessions werden im Backend-Thread erzeugt und zerstört.
- Zwei begrenzte Mailboxen verwenden ereignisgesteuerte Weckaufträge. Überlast führt zu Failed.
- publish() übernimmt eigene Werte, keine geliehenen Busobjekte.
- finished() bestätigt die geordnete Session-Beendigung; die Destruktion verbindet den Worker ohne GUI-Rückruf.
- Der Vertrag ist eine kompatibel gebaute C++-Plugin-Schnittstelle, keine compilerunabhängige C-ABI.
- Automatische SEN-Objektdiscovery und fachliche Datenfeeds folgen später.
