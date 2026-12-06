# serial-control-cli Specification

## Purpose
TBD - created by archiving change add-serial-control-cli. Update Purpose after archive.
## Requirements
### Requirement: Gemeinsames begrenztes serielles CLI

Die Normalfirmware SHALL bei 115200 Baud genau einen Serial-Befehlsleser betreiben. Dieser SHALL LF- und CRLF-Zeilen verarbeiten, leere Zeilen ignorieren, maximal 64 Eingabebytes pro Loop bearbeiten und maximal 256 Bytes je Zeile ohne Abschluss puffern. Eine überlange Zeile SHALL vollständig bis LF verworfen werden und genau eine generische Fehlermeldung erzeugen. Unbekannte Befehle, falsche Argumentzahlen, unerlaubte Steuerzeichen und fehlerhafte Syntax SHALL ohne Zustandsänderung verständlich abgewiesen werden. Serial-Verarbeitung SHALL nicht auf vollständige Eingabe oder Netzwerkantworten warten.

#### Scenario: Teilweise und aufeinanderfolgende Zeilen
- **WHEN** ein Befehl über mehrere Ticks eintrifft und danach zwei vollständige Befehle mit LF beziehungsweise CRLF folgen
- **THEN** wird jede vollständige Zeile genau einmal in Empfangsreihenfolge ausgeführt und eine unvollständige Zeile blockiert weder Netzwerk noch Anzeige

#### Scenario: Überlauf mit ausführbar wirkendem Rest
- **WHEN** eine Zeile mehr als 256 Bytes und danach vor ihrem LF einen gültig aussehenden Befehl enthält
- **THEN** wird die ganze Zeile ohne Seiteneffekt verworfen, genau ein Fehler gemeldet und die nächste vollständige Zeile normal verarbeitet

#### Scenario: Ungültiger Befehl
- **WHEN** `time set 12 30 extra`, ein unbekannter Befehl oder eine Zeile mit NUL eingeht
- **THEN** erscheint ein Fehler ohne Wiederholung der Eingabe und ohne Änderung von Übersteuerung oder WLAN-Konfiguration

### Requirement: Hilfe und geheimnisfreier Status

`help` SHALL alle unterstützten Befehle, Zahlenbereiche, Quote-/Escape-Regeln und den Unterschied zwischen flüchtiger Übersteuerung und persistentem WLAN erklären. `status` SHALL Zeitgültigkeit, Automatik/Übersteuerung je Kanal, effektive Instrumentwerte, PWM-Bereitschaft sowie WLAN-Verbindungs-/Einrichtungsphase zeigen. CLI-Ausgaben SHALL weder Eingabezeilen spiegeln noch WLAN-Passwörter ausgeben, auch nicht bei Syntax-, Verbindungs- oder Speicherfehlern. Temporäre CLI-Passwortpuffer SHALL nach Verwendung bestmöglich gelöscht werden. Die bestehende ausschließlich lokale Ausgabe des Setup-AP-Passworts bleibt unverändert.

#### Scenario: Zustand nach manuellem Eingriff
- **WHEN** ein Stunden-Override aktiv ist und `status` eingeht
- **THEN** zeigt die Antwort Stunden als manuell mit festem Wert, Minuten als automatisch und den tatsächlichen Zeit-/PWM-/WLAN-Zustand ohne Passwort

#### Scenario: Fehler einer geheimnishaltigen Eingabe
- **WHEN** ein `wifi set`-Befehl mit Testpasswort wegen Syntax, ungültiger Credentials, Verbindung oder Speicher fehlschlägt
- **THEN** enthalten weder Echo, Fehler, Status noch spätere Abschlussmeldung das Passwort oder die vollständige Eingabezeile

### Requirement: Feste kanalweise Instrumentübersteuerung

`time set <hours> <minutes>` SHALL beide Kanäle atomar übersteuern. `time hour <hours>` beziehungsweise `time minute <minutes>` SHALL nur den benannten Override setzen oder ersetzen und den anderen Kanalzustand erhalten. Werte SHALL ausschließlich ganze Dezimalzahlen ohne Vorzeichen sein, mit Stunden 0–24 und Minuten 0–60 einschließlich Skalenendpunkten. Ungültige Eingaben SHALL keinerlei Teiländerung vornehmen. Gesetzte Werte SHALL ohne zeitlichen Fortschritt bis `time auto` oder Reset aktiv bleiben. `time auto` SHALL beide Overrides idempotent löschen. Overrides SHALL ausschließlich im RAM liegen, niemals Systemzeit, NTP oder Kalibrierung verändern und spätestens beim nächsten sekündlichen Anzeigeupdate wirksam sein.

#### Scenario: Beide Skalen am Endpunkt
- **WHEN** `time set 24 60` ohne gültige NTP-Zeit eingeht
- **THEN** fordern beide Kanäle spätestens beim nächsten Anzeigeupdate ihren bestehenden kalibrierten Vollausschlag an und behalten ihn ohne Fortschritt bei

#### Scenario: Einzelnen Kanal ändern
- **WHEN** nach `time set 12 30` der Befehl `time minute 15` eingeht
- **THEN** bleibt der Stunden-Override 12 und nur der Minuten-Override wird zu 15

#### Scenario: Einzelner Override bei Automatik
- **WHEN** nach einem Reset nur `time hour 6` eingeht
- **THEN** wird Stunde 6 fest angezeigt und Minuten folgen weiter gültiger automatischer Zeit beziehungsweise bleiben ohne gültige Zeit null

#### Scenario: Werte strikt prüfen
- **WHEN** `time set 25 30`, `time set 12 61`, `time set 12 -1`, `time set 12 1.5` oder ein numerisch überlaufendes Argument eingeht
- **THEN** bleibt der gesamte bisherige Override-Zustand unverändert und ein Fehler wird gemeldet

#### Scenario: Widerruf und Neustart
- **WHEN** ein Override aktiv ist und `time auto` eingeht oder das Gerät neu startet
- **THEN** sind beide Overrides deaktiviert und die aktuelle Automatik einschließlich Nullstellung ohne gültige Zeit gilt wieder; kein Override wird aus persistentem Speicher geladen

### Requirement: Serielle WLAN-Einrichtung mit gemeinsamer Persistenz

`wifi set "<ssid>" "<password>"` SHALL ein vollständiges Credential-Paar übernehmen. Beide Argumente SHALL doppelt zitiert werden; Leerzeichen innerhalb der Quotes SHALL unverändert bleiben, `\"` und `\\` SHALL als Quote beziehungsweise Backslash dekodiert werden und andere Escape-Sequenzen SHALL abgewiesen werden. Ein leeres Passwort SHALL durch `""` darstellbar sein. Die bestehenden Credential-Regeln SHALL gelten: SSID 1–32 Bytes ohne NUL, Passwort leer für offene Netze oder 8–63 Bytes beziehungsweise 64 Hexzeichen. Serial und Web SHALL denselben Controller und versionierten NVS-Datensatz verwenden. Ein bereits belegter Kandidatenablauf SHALL als Busy ohne Änderung abgewiesen werden.

Ein angenommener Kandidat SHALL zunächst nur als ausstehend bestätigt und asynchron maximal 15 Sekunden auf STA-Verbindung mit IP geprüft werden. Erst danach SHALL das vollständige Paar persistent gespeichert werden; NTP-Erfolg SHALL keine Voraussetzung sein. Serial SHALL für den eigenen Auftrag später gespeicherten Erfolg, Verbindungsfehler, Speicherfehler oder Abbruch melden. Fehler SHALL den bisherigen persistenten Satz erhalten. Beim nächsten Boot SHALL der gespeicherte Satz unverändert Vorrang vor Build-Credentials haben. `wifi setup` und `wifi cancel` SHALL erhalten bleiben, einschließlich bestehender Portal-Schließ-/Abbruchregeln und 10-Sekunden-Schließphase nach Speichererfolg.

#### Scenario: Zugangsdaten mit Leerzeichen und Sonderzeichen
- **WHEN** ein syntaktisch korrekt zitierter Befehl mit Leerzeichen sowie maskierten Quotes und Backslashes eingeht
- **THEN** erhält der Controller exakt die dekodierten Bytes und beginnt bei gültigen Credentials einen nichtblockierenden Kandidatversuch

#### Scenario: Offenes Netz
- **WHEN** `wifi set "Testnetz" ""` eingeht
- **THEN** wird das Paar als Kandidat für ein offenes Netz behandelt und nach denselben Verbindungs-/Speicherregeln verarbeitet

#### Scenario: Persistenz nach erfolgreicher Verbindung
- **WHEN** ein CLI-Kandidat eine IP erhält, erfolgreich gespeichert wird und das Gerät neu startet
- **THEN** meldet Serial zunächst Pending und dann gespeicherten Erfolg; nach dem Reset wird dieses Paar aus dem bestehenden NVS-Datensatz verwendet, während Overrides deaktiviert sind

#### Scenario: Fehler und Reset vor Speichererfolg
- **WHEN** der Kandidat nach 15 Sekunden keine IP hat, die Speicherung fehlschlägt oder vor Speichererfolg ein Reset erfolgt
- **THEN** wird kein neuer persistenter Erfolg behauptet und der vorherige gespeicherte Credential-Satz bleibt erhalten

#### Scenario: Web und Serial konkurrieren
- **WHEN** bereits ein Web- oder Serial-Kandidat den gemeinsamen Ablauf belegt und ein weiterer CLI-Kandidat eingeht
- **THEN** erhält der zweite Kandidat Busy und ersetzt weder den laufenden Versuch noch gespeicherte Daten

#### Scenario: Kandidat abbrechen
- **WHEN** während eines CLI-Kandidatversuchs `wifi cancel` eingeht
- **THEN** wird der bestehende Abbruchpfad verwendet und Serial meldet Abbruch ohne den bisherigen NVS-Satz zu ändern
