# Network Gauge Clock

## Purpose

Lokale NTP-Zeit auf Stunden- und Minuteninstrumenten anzeigen, mit privater WLAN-Konfiguration und definiertem Verhalten bei Netzausfällen.

## Requirements

### Requirement: Lokale und nicht versionierte Konfiguration

Das Projekt SHALL eine kopierbare `config.example.h` im Projektstamm mit ausschließlich leeren oder erfundenen WLAN-Werten und Einstellungen für SSID, Passwort, NTP-Server, POSIX-Zeitzone und beide Kalibrierwerte bereitstellen. Die lokale `config.h` SHALL über `/config.h` in `.gitignore` ausgeschlossen und vom Build optional eingebunden werden. Ohne Datei oder mit leerer SSID SHALL der Build erfolgreich bleiben, WLAN deaktiviert sein und beide Instrumente null anzeigen. Bestehende lokale Konfiguration SHALL nicht überschrieben werden.

#### Scenario: Frisches Checkout ohne Geheimnisse
- **WHEN** ohne `config.h` gebaut und gestartet wird
- **THEN** ist der Build erfolgreich und ein serieller Hinweis erklärt die fehlende Konfiguration, ohne WLAN-Verbindungsversuche oder Instrumentausgabe zu aktivieren

#### Scenario: Lokale Credentials einrichten
- **WHEN** der Nutzer `config.example.h` zu `config.h` kopiert und lokal echte Zugangsdaten einträgt
- **THEN** verwendet ein neuer Build die lokale Datei, `git check-ignore config.h` bestätigt den Ausschluss und das Beispiel bleibt ohne echte Geheimnisse versionierbar

### Requirement: Geheimnisse nicht ausgeben

Die Firmware und Tests SHALL keine Passwörter oder vollständigen Konfigurationsinhalte protokollieren. Die Dokumentation SHALL darauf hinweisen, dass Credentials im konfigurierten Firmwareimage enthalten sind und `.gitignore` bereits getrackte Dateien nicht nachträglich entfernt.

#### Scenario: Verbindung scheitert
- **WHEN** WLAN-Anmeldung oder NTP-Synchronisation fehlschlägt
- **THEN** enthält die Statusausgabe die Fehlerphase, aber kein Passwort und keinen Dump der Konfiguration

### Requirement: NTP und lokale Zeitzone

Die Firmware SHALL Uhrzeit über WLAN und SNTP beziehen und erst nach bestätigter initialer SNTP-Synchronisation dieser Boot-Sitzung als gültig behandeln. Sie SHALL konfigurierbare NTP- und POSIX-Zeitzonenwerte verwenden, mit `pool.ntp.org` und `CET-1CEST,M3.5.0,M10.5.0/3` als Standards. Sommerzeit SHALL durch Zeitzonenumrechnung statt festem UTC-Offset berücksichtigt werden.

#### Scenario: Erste Synchronisation
- **WHEN** nach WLAN-Verbindung eine gültige erste SNTP-Synchronisation bestätigt wird
- **THEN** wechselt die Anzeige von null zur lokalen Stunden-/Minutenzeit

#### Scenario: Deutsche Sommerzeit
- **WHEN** dieselbe UTC-Tageszeit für einen Winter- und einen Sommertermin in der Standardzeitzone umgerechnet wird
- **THEN** wird im Winter UTC+1 und im Sommer UTC+2 für die Instrumentabbildung verwendet

### Requirement: Nichtblockierendes Wiederverbinden und Holdover

Verbindungsaufbau und Wiederholungen SHALL ohne endlose blockierende Warteschleifen erfolgen. Ein WLAN-Versuch SHALL nach 15 Sekunden als ausstehend/fehlgeschlagen gemeldet und nach 30 Sekunden Abstand erneut versucht werden. Ohne erste NTP-Antwort SHALL nach 30 Sekunden ein Status erscheinen und die Ausgabe null bleiben, während weitere Synchronisation möglich bleibt. Nach erfolgreicher Synchronisation SHALL die Uhr bei WLAN-Ausfall mit Systemzeit weiterlaufen und Wiederverbindung parallel versuchen. Bei Neustart oder nicht lesbarer Zeit SHALL die Ausgabe null sein.

#### Scenario: Netz fehlt beim Start
- **WHEN** das konfigurierte WLAN nicht erreichbar ist
- **THEN** bleiben Diagnose und Retry-Ablauf aktiv und beide Instrumente auf null

#### Scenario: WLAN fällt nach Synchronisation aus
- **WHEN** das Netz nach einer bestätigten Synchronisation ausfällt
- **THEN** läuft die Anzeige mit der lokalen Systemzeit weiter und die Firmware versucht ohne Stillstand eine Wiederverbindung

### Requirement: Kontinuierliche 24-Stunden- und Minutenabbildung

Mindestens einmal pro Sekunde SHALL gültige lokale Zeit als Stundenanteil `(h*3600+m*60+s)/86400` und Minutenanteil `(m*60+s)/3600` an die begrenzte PWM-Abbildung übergeben werden. Die Skalen SHALL 0–24 Stunden und 0–60 Minuten darstellen; Tages-/Stundenwechsel und NTP-/Sommerzeitsprünge SHALL unmittelbar übernommen werden.

#### Scenario: Mittag und halbe Minuteinskala
- **WHEN** die lokale Zeit 12:30:00 ist
- **THEN** beträgt der Stundenanteil 12,5/24 und der Minutenanteil 0,5

#### Scenario: Tageswechsel
- **WHEN** die lokale Zeit von 23:59:59 auf 00:00:00 wechselt
- **THEN** springen beide Instrumentanteile auf null, ohne jemals einen Wert oberhalb des jeweiligen Vollausschlags anzufordern
