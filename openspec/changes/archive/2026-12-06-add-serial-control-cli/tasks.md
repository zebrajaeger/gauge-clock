## 1. Host-testbare CLI-Grundlage

- [x] 1.1 Arduino-unabhängige CLI-Komponente mit injizierbaren Ausgabe-/Befehlsadaptern und begrenztem Zeilenpuffer anlegen; LF/CRLF, Leerzeilen, 64-Byte-Tickbudget und 256-Byte-Zeilengrenze implementieren.
- [x] 1.2 Strikte Tokenisierung und Argumentvalidierung implementieren: dezimale Ganzzahlen, zitierte WLAN-Argumente, Quote-/Backslash-Escapes, Steuerzeichenabwehr und vollständiges Verwerfen überlanger Zeilen bis LF.
- [x] 1.3 Parser-Hosttests für fragmentierte/mehrere Zeilen, Grenzlängen, Überlauf-Recovery, Zahlenüberlauf, ungültige Argumente und unveränderte Zustände bei Fehlern ergänzen.

## 2. Flüchtige Instrumentübersteuerung

- [x] 2.1 RAM-Zustand für unabhängige Stunden-/Minuten-Overrides und `time set`, `time hour`, `time minute`, `time auto` implementieren; beide Argumente vor atomarer Paaränderung validieren.
- [x] 2.2 Host-testbare Auswahl effektiver Anteile ergänzen: manuell Stunde/24 und Minute/60, sonst bestehender Automatikanteil beziehungsweise null ohne gültige Zeit; Systemzeit und `timeFractions()` unverändert lassen.
- [x] 2.3 Tests für feste Werte ohne Fortschritt, Endpunkte 0/24/60, kanalweise Änderungen, NTP während Override, Widerruf, neu initialisierten Boot-Zustand und unveränderte PWM-Begrenzung/Fehlerabschaltung ergänzen.

## 3. Gemeinsamer WLAN-Befehlsadapter

- [x] 3.1 `WifiPortal` um schmale Methoden für Setup, Cancel, Credential-Einreichung und geheimnisfreien Status ergänzen; bestehenden `portal::Controller` und `CredentialStore` weiterverwenden.
- [x] 3.2 `wifi set` über die bestehende Credential-Validierung und Kandidatenzustandsmaschine anbinden; Busy vor Zustandsänderung prüfen und direkte oder doppelte NVS-Schreibpfade ausschließen.
- [x] 3.3 Serial-Auftrag bis zum Abschluss verfolgen und Pending, gespeicherten Erfolg, Verbindungsfehler, Speicherfehler sowie Abbruch unterscheiden; Passwortpuffer nach Verwendung bestmöglich löschen, keine Rohzeilen ausgeben.
- [x] 3.4 Fake-Radio-/Store-Tests für IP vor Persistenz, 15-Sekunden-Timeout, Speicherfehler, Reset vor/nach Erfolg, offene Netze, Sonderzeichen, Web-/CLI-Busy und Cancel ergänzen; bestehenden NVS-Satz bei Fehlern erhalten.

## 4. Firmware-Anbindung und Bedienung

- [x] 4.1 Bisherigen Serial-Leser aus `WifiPortal` entfernen und genau einen CLI-Tick in die normale Main-Loop integrieren; `wifi setup`/`wifi cancel` kompatibel erhalten.
- [x] 4.2 Effektive Kanalanteile vor der bestehenden PWM-Ausgabe einsetzen, Änderungen spätestens beim nächsten sekündlichen Update anzeigen und NTP-/Portal-/Holdover-Ticks unbeeinträchtigt lassen.
- [x] 4.3 `help`, `status` und kurze eindeutige Antwortzeilen ergänzen; tatsächlichen Modus und PWM-Zustand zeigen und mit Tests sicherstellen, dass auch Fehler-/Abschlussausgaben keine Testpasswörter enthalten.
- [x] 4.4 README um Terminaleinstellungen, alle Befehle mit erfundenen Beispielen, feste Instrumentwerte einschließlich Vollausschlag, Widerruf/Reset, WLAN-Persistenz nach Verbindungserfolg sowie UART-/Terminal-/NVS-Sicherheitsgrenzen ergänzen.

## 5. Verifikation

- [x] 5.1 Neue Suiten in die vorhandenen Host-Testskripte integrieren und alle bisherigen sowie neuen Logic-/Portal-/PWM-/CLI-Tests erfolgreich ausführen.
- [x] 5.2 Normalfirmware und vorhandene Experiment-Umgebungen bauen; bestätigen, dass keine neuen Bibliotheken oder NVS-Migrationen nötig sind und Experimentausgaben nicht umdefiniert wurden.
- [x] 5.3 Auf Hardware mit Zustimmung manuelle Endpunkte, kanalweise Automatik, Widerruf und Override-Verlust nach Reset prüfen; WLAN-Testnetz über Serial setzen, dauerhafte Übernahme nach Erfolg und Erhalt alter Daten bei Fehlversuch/Reset prüfen. Ohne Hardwarezugang als ausstehend dokumentieren, nicht als bestanden markieren.
- [x] 5.4 OpenSpec-Change strikt validieren und Implementierung gegen sämtliche Szenarien beider Delta-Spezifikationen abgleichen.

## Verifikationsstand

- 2026-12-05: Host-Suiten erfolgreich, einschließlich CLI-Parser, Override-Auswahl, PWM-Sicherheitsregeln und gemeinsamem WLAN-Controller mit Fake-Radio/Store.
- Normalfirmware: Build erfolgreich, 951325 Bytes Flash / 48756 Bytes RAM; alle acht bestehenden Experiment-Umgebungen ebenfalls erfolgreich gebaut. Keine neuen Abhängigkeiten oder NVS-Formate.
- 2026-12-06 nach ausdrücklicher Freigabe: Normalfirmware auf COM10 mit 921600 Baud hochgeladen, Flash-Hashes verifiziert. `tests/hardware_cli.py` mit 115200 Baud erfolgreich ausgeführt: Hilfe/Status, Endpunkte 0/24/60, feste/kanalweise Werte, ungültige Eingabe ohne Teilwirkung, Widerruf und Override-Verlust nach Reset.
- Reale vorhandene lokale Build-Credentials ausschließlich im Speicher des Testprozesses verwendet und per CLI verbunden/gespeichert; Neustart erreichte wieder WLAN/NTP. Fehlender Testnetz-Kandidat lief in Timeout; Reset danach sowie Reset vor Kandidaterfolg erhielten die funktionierenden gespeicherten Daten. Keine Passwörter oder rohen Serial-Logs ausgegeben, keine Host-Netzwerkeinstellungen geändert.
- Abschlusszustand: beide Kanäle automatisch, WLAN verbunden, Zeit gültig, PWM bereit, Setup geschlossen, COM10 freigegeben. Die vorhandenen Build-Zugangsdaten wurden bewusst als persistenter Satz bestätigt; kein Auslesen oder Vergleichen vorheriger NVS-Geheimnisse.
- Grenze der Hardwareprüfung: serielle Firmware-/Statusbeobachtung, keine visuelle Zeigerkontrolle, Strommessung oder elektrische PWM-/Oszilloskopmessung. Speicherfehler und elektrische Softwaregrenzen sind durch Host-Doubles geprüft, nicht durch injizierte Hardwarefehler.
- Strikte OpenSpec-Validierung und `git diff --check` erfolgreich. Szenarien beider Delta-Specs durch Parser-/Override-/PWM-/Controller-Hosttests sowie die beschriebenen realen CLI-/WLAN-/Reset-Abläufe abgedeckt.
