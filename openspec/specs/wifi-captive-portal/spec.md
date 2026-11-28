# wifi-captive-portal Specification

## Purpose
TBD - created by archiving change add-wifi-captive-portal. Update Purpose after archive.
## Requirements
### Requirement: Geschützter Setup-AP und lokale Erreichbarkeit

Das Gerät SHALL einen WPA2-Setup-AP `GaugeClock-XXXXXX` mit gerätespezifischem zufälligem Passwort von mindestens 12 alphanumerischen Zeichen und Portal unter `http://192.168.4.1` anbieten. Das Setup-Passwort SHALL geräteseitig persistent bleiben und ausschließlich zur lokalen Setup-Anmeldung über Serial angezeigt werden. Das Portal SHALL nur über die AP-Schnittstelle erreichbar sein und ohne externe Assets funktionieren.

#### Scenario: Ersteinrichtung ohne WLAN
- **WHEN** keine nutzbaren NVS- oder Build-Credentials vorhanden sind
- **THEN** startet der Setup-AP, die lokale serielle Ausgabe nennt seine Zugangsinformationen und ein verbundenes Smartphone kann die Einstellungsseite an 192.168.4.1 öffnen

#### Scenario: Setup manuell öffnen
- **WHEN** die serielle Zeile `wifi setup` bei funktionierendem WLAN eingeht
- **THEN** öffnet der Setup-AP ohne Löschen vorhandener Credentials und ohne Zurücksetzen gültiger Uhrzeit

### Requirement: Captive-DNS und HTTP-Erkennung

Das Portal SHALL DNS-A-Anfragen auf die AP-Adresse beantworten und gängige Android-, Apple- und Windows-HTTP-Captive-Probes sowie fremde Hosts/unbekannte GET-Seiten zur kanonischen Portaladresse führen. Die kanonische Seite SHALL ohne Redirect-Schleife öffnen. Eigene API-Pfade SHALL ihre API-Antworten behalten. HTTPS-Interception SHALL nicht erfolgen; die Anleitung SHALL den manuellen HTTP-Zugang nennen und automatische Fensteröffnung als clientabhängig kennzeichnen.

#### Scenario: Automatische Erkennung unterstützen
- **WHEN** ein Client eine unterstützte HTTP-Captive-Probe im Setup-Netz ausführt
- **THEN** erhält er eine Portalantwort beziehungsweise Weiterleitung statt einer Internet-Erfolgsantwort

#### Scenario: Kein automatisches Fenster
- **WHEN** das Smartphone keinen Captive-Assistenten öffnet
- **THEN** kann der Nutzer die vollständige Einrichtung manuell über `http://192.168.4.1` durchführen

### Requirement: WLAN-Auswahl und manuelle Eingabe

Die mobile Oberfläche SHALL eine asynchron ermittelte Liste sichtbarer SSIDs mit RSSI und Sicherheitskennzeichnung, stärkstes Signal zuerst, bereitstellen. Gleiche SSIDs SHALL mit dem stärksten RSSI dedupliziert und leere SSIDs ausgelassen werden. Ein freies SSID-Feld, Passwortfeld und erneuter Scan SHALL unabhängig von der Liste verfügbar sein. Maximal 30 sichtbare SSIDs und ein Scan je 10 Sekunden SHALL die Ressourcen begrenzen; parallele Scans oder Scans während Kandidatverbindung SHALL nicht gestartet werden. Nicht unterstützte Sicherheitsmodi SHALL kenntlich sein.

#### Scenario: Sortierte Scanliste
- **WHEN** der Scan A mit -80 und -45 dBm, B mit -60 dBm und eine leere SSID liefert
- **THEN** zeigt die Liste A mit -45 dBm vor B mit -60 dBm und keine leere Auswahl

#### Scenario: Verstecktes oder nicht erkanntes Netz
- **WHEN** der Scan leer ist oder ein gewünschtes Netz nicht erscheint
- **THEN** kann der Nutzer eine eigene SSID und ein Passwort eingeben und einen Verbindungsversuch starten

#### Scenario: Nicht vertrauenswürdige SSID
- **WHEN** eine SSID Anführungszeichen oder HTML-/Skriptzeichen enthält
- **THEN** wird sie nur als Text dargestellt und ohne unbeabsichtigte Zeichenänderung ausgewählt, ohne Skriptausführung

### Requirement: Validierte asynchrone Einrichtung

Das Portal SHALL Kandidaten per POST mit maximal 1 KiB Body annehmen, SSIDs mit 1–32 Bytes ohne NUL und leere Passwörter für offene Netze beziehungsweise gültige WPA-Passphrasen mit 8–63 Bytes oder 64 Hexzeichen validieren. Schreibende Requests SHALL Portal-Token und Host-/Origin-Prüfung verwenden. Passwörter SHALL nicht in URLs, Logs, Scan-/Statusantworten oder vorbefüllten Feldern erscheinen. Antworten SHALL `Cache-Control: no-store` setzen. Parallele Kandidaten SHALL als Busy abgewiesen werden.

#### Scenario: Ungültige Eingabe
- **WHEN** eine leere SSID, ein ungültiges Passwort oder ein fehlendes Portal-Token übermittelt wird
- **THEN** wird der Request abgewiesen, ohne Credentials zu ändern oder einen Verbindungsversuch zu starten

#### Scenario: Falsches WLAN-Passwort
- **WHEN** ein formal gültiger Kandidat innerhalb 15 Sekunden keine STA-Verbindung mit IP-Adresse erreicht
- **THEN** zeigt das Portal einen Fehler, bleibt erreichbar und behält den bisherigen persistenten Credential-Satz

### Requirement: Persistenz nur nach Verbindungserfolg

Kandidaten SHALL bis zur STA-Verbindung mit gültiger IP nur im RAM verbleiben und erst danach als einzelner versionierter NVS-Datensatz gespeichert werden. Unkontrollierte WiFi-Auto-Persistenz SHALL deaktiviert sein. Speicherfehler SHALL keinen Erfolg melden und den bisherigen Datensatz erhalten. Nach erfolgreichem Speichern SHALL die Seite Erfolg melden und AP, DNS und HTTP nach 10 Sekunden schließen; NTP-Erfolg SHALL keine Speichervoraussetzung sein. `wifi cancel` SHALL das Portal ohne Änderung gespeicherter Credentials schließen.

#### Scenario: Einrichtung und Neustart
- **WHEN** ein Kandidat eine IP erhält, erfolgreich gespeichert wird und das Gerät später neu startet
- **THEN** verwendet es diesen Credential-Satz ohne erneute Eingabe und das Portal schließt nach der Erfolgsbestätigung

#### Scenario: Speicherfehler
- **WHEN** die Verbindung erfolgreich ist, aber das Schreiben des NVS-Datensatzes fehlschlägt
- **THEN** meldet das Portal einen Speicherfehler, bleibt offen und überschreibt den bisherigen Datensatz nicht mit einem unvollständigen Paar
