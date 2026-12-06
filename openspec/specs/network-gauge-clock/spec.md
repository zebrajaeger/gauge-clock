# Network Gauge Clock

## Purpose

Lokale NTP-Zeit auf Stunden- und Minuteninstrumenten anzeigen, mit privater WLAN-Konfiguration und definiertem Verhalten bei Netzausfällen.
## Requirements
### Requirement: Lokale und nicht versionierte Konfiguration

Das Projekt SHALL eine kopierbare `config.example.h` im Projektstamm mit ausschließlich leeren oder erfundenen WLAN-Werten und Einstellungen für SSID, Passwort, NTP-Server, POSIX-Zeitzone und beide Kalibrierwerte bereitstellen. Die lokale `config.h` SHALL über `/config.h` in `.gitignore` ausgeschlossen und vom Build optional eingebunden werden. Für WLAN SHALL ein gültiger persistenter NVS-Credential-Satz Vorrang vor nichtleeren Build-Credentials haben. Ohne beide Quellen SHALL der Build erfolgreich bleiben und das Gerät einen Setup-AP anbieten; Instrumente SHALL vor erster gültiger NTP-Zeit null anzeigen. Bestehende lokale Konfiguration SHALL nicht überschrieben werden. NTP-, Zeitzonen- und Kalibrierwerte SHALL weiterhin aus der bestehenden Konfiguration stammen.

#### Scenario: Frisches Checkout ohne Geheimnisse
- **WHEN** ohne `config.h` gebaut und ohne gespeicherte WLAN-Daten gestartet wird
- **THEN** ist der Build erfolgreich, das Gerät öffnet Setup und Instrumentausgabe bleibt bis zur ersten gültigen NTP-Synchronisation null

#### Scenario: Lokale Credentials einrichten
- **WHEN** der Nutzer `config.example.h` zu `config.h` kopiert und lokal echte Zugangsdaten einträgt, aber kein gültiger NVS-Satz existiert
- **THEN** verwendet ein neuer Build die lokale Datei, `git check-ignore config.h` bestätigt den Ausschluss und das Beispiel bleibt ohne echte Geheimnisse versionierbar

#### Scenario: Persistente Portal-Credentials haben Vorrang
- **WHEN** sowohl ein gültiger NVS-Satz als auch Build-Credentials vorhanden sind
- **THEN** verwendet das Gerät die NVS-Credentials und verändert `config.h` nicht

#### Scenario: Ungültiger Speicherinhalt
- **WHEN** der NVS-Datensatz fehlt, eine unbekannte Version hat oder ungültige Längen enthält
- **THEN** wird er nicht als gültiger Credential-Satz verwendet und die Auswahl geht auf Build-Credentials beziehungsweise Setup über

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

Verbindungsaufbau und Wiederholungen SHALL ohne endlose blockierende Warteschleifen erfolgen. Ein normaler WLAN-Versuch SHALL nach 15 Sekunden als ausstehend/fehlgeschlagen gemeldet und nach 30 Sekunden Abstand erneut versucht werden. Nach 60 Sekunden durchgehender WLAN-Nichterreichbarkeit mit konfigurierten Credentials SHALL zusätzlich Setup starten; ein nicht erreichbarer NVS-Satz SHALL nicht still durch Build-Credentials ersetzt werden. Ein reiner NTP-Ausfall SHALL kein Setup auslösen. Ohne erste NTP-Antwort SHALL nach 30 Sekunden ein Status erscheinen und die Ausgabe null bleiben, während weitere Synchronisation möglich bleibt. Nach erfolgreicher Synchronisation SHALL die Uhr bei WLAN-Ausfall, Portalbetrieb und Netzwechsel mit Systemzeit weiterlaufen und Wiederverbindung parallel versuchen. Bei Neustart oder nicht lesbarer Zeit SHALL die Ausgabe null sein. Portal, Scan und Kandidatversuch SHALL koordiniert durch einen WLAN-Zustandsablauf gesteuert werden, ohne die sekündliche Anzeige auf Netzwerkantworten warten zu lassen.

#### Scenario: Netz fehlt beim Start
- **WHEN** das konfigurierte WLAN 60 Sekunden ununterbrochen nicht erreichbar ist
- **THEN** bleiben Diagnose und Retry-Ablauf aktiv, Setup wird geöffnet und beide Instrumente bleiben ohne initiale NTP-Zeit null

#### Scenario: WLAN fällt nach Synchronisation aus
- **WHEN** das Netz nach einer bestätigten Synchronisation ausfällt
- **THEN** läuft die Anzeige mit der lokalen Systemzeit weiter, die Firmware versucht eine Wiederverbindung und öffnet nach 60 Sekunden ununterbrochenem Ausfall zusätzlich Setup

#### Scenario: NTP allein nicht erreichbar
- **WHEN** eine WLAN-Verbindung mit IP besteht, aber NTP nicht antwortet
- **THEN** meldet die Firmware den NTP-Wartezustand, ohne allein deswegen einen Setup-AP zu starten

#### Scenario: Netzwerk wird im Portal gewechselt
- **WHEN** bei bereits gültiger Systemzeit ein Scan oder Kandidatverbindungsversuch läuft
- **THEN** bleiben die sekündliche Anzeige und PWM-Begrenzung aktiv und ein erfolgreich verbundenes Netz wird weiter für NTP verwendet

### Requirement: Kontinuierliche 24-Stunden- und Minutenabbildung

Mindestens einmal pro Sekunde SHALL gültige lokale Zeit als diskreter Stundenanteil `h/24.0` und kontinuierlicher Minutenanteil `(m*60+s)/3600.0` an die begrenzte PWM-Abbildung übergeben werden. Minuten und Sekunden SHALL den Stundenanteil nicht beeinflussen. Die Skalen SHALL 0–24 Stunden und 0–60 Minuten darstellen; die reguläre Stundenanzeige SHALL die lokale Stunde 0..23 darstellen und innerhalb derselben lokalen Stunde unverändert bleiben. Tages-/Stundenwechsel und NTP-/Sommerzeitsprünge SHALL beim nächsten regulären sekündlichen Anzeigeupdate direkt übernommen werden, ohne zusätzliche Animation oder Nachholen übersprungener Stunden. Ungültige Zeiteingaben SHALL beide Anteile null ergeben. Bestehende Regeln zur Zeitgültigkeit, Ausgabe vor erster Synchronisation, Holdover, Kalibrierung und PWM-Begrenzung SHALL unverändert gelten.

#### Scenario: Mittag und halbe Minuteinskala
- **WHEN** die lokale Zeit 12:30:00 ist
- **THEN** beträgt der Stundenanteil 12/24 und der Minutenanteil 0,5
#### Scenario: Unveränderte Stundenposition innerhalb einer Stunde
- **WHEN** die lokale Zeit von 12:00:00 bis 12:59:59 fortschreitet
- **THEN** bleibt der Stundenanteil stets 12/24, während sich der Minutenanteil sekündlich entsprechend der Zeit verändert
#### Scenario: Sprung zur nächsten Stunde
- **WHEN** die lokale Zeit von 12:59:59 auf 13:00:00 wechselt
- **THEN** wechselt der Stundenanteil beim nächsten Anzeigeupdate von 12/24 auf 13/24 und der Minutenanteil auf null

#### Scenario: Tageswechsel
- **WHEN** die lokale Zeit von 23:59:59 auf 00:00:00 wechselt
- **THEN** springen beide Instrumentanteile auf null, ohne jemals einen Wert oberhalb des jeweiligen Vollausschlags anzufordern
#### Scenario: NTP oder Sommerzeit korrigiert die Stunde
- **WHEN** sich die gültige lokale Uhrzeit durch NTP oder Zeitzonenumrechnung beispielsweise von 02:45:00 auf 02:10:00 oder von 02:59:59 auf 03:00:00 ändert
- **THEN** wird direkt der Anteil der resultierenden lokalen Stunde ausgegeben, im ersten Fall unverändert 2/24 und im zweiten Fall 3/24, und die Minutenanzeige folgt der korrigierten Zeit
#### Scenario: Ungültige Zeiteingabe
- **WHEN** Stunde, Minute oder Sekunde außerhalb ihres gültigen Bereichs liegt
- **THEN** liefert die Zeitabbildung für beide Kanäle null

### Requirement: Vorrang flüchtiger Instrumentübersteuerungen

Die Normalfirmware SHALL vor der PWM-Ausgabe für jeden Kanal einen aktiven seriellen Override gegenüber der automatischen Zeitabbildung priorisieren. Manuelle Stundenwerte 0–24 SHALL als `hours/24.0` und manuelle Minutenwerte 0–60 als `minutes/60.0` ausgegeben werden, ohne Sekundenfortschritt oder Abhängigkeit von gültiger NTP-Zeit. Bestehende Regeln zur Nullstellung ohne gültige Zeit, zur automatischen Stunden-/Minutenabbildung und zu Holdover SHALL weiterhin für nicht übersteuerte Kanäle gelten. Änderungen SHALL spätestens beim nächsten sekündlichen Anzeigeupdate übernommen werden. NTP und Systemzeit SHALL im Hintergrund unverändert weiterlaufen. Nach gemeinsamem Widerruf oder Reset SHALL die aktuelle automatische Zeit beziehungsweise null ohne gültige Zeit für beide Kanäle gelten. Kalibrierung, PWM-Begrenzung und Fehlerabschaltung SHALL auch bei Override unverändert gelten.

#### Scenario: Abgleich ohne Netz
- **WHEN** noch keine NTP-Synchronisation stattgefunden hat und nur Stunde 24 manuell übersteuert wird
- **THEN** zeigt der Stundenkanal seinen kalibrierten Vollausschlag und der nicht übersteuerte Minutenkanal null

#### Scenario: Synchronisation während Übersteuerung
- **WHEN** während eines festen Stunden-/Minuten-Overrides NTP synchronisiert oder die Systemzeit fortschreitet
- **THEN** bleiben die manuellen Instrumentwerte unverändert und nach `time auto` erscheinen beim nächsten Anzeigeupdate die dann aktuellen automatischen Werte

#### Scenario: Übersteuerung umgeht keine Sicherheitsgrenze
- **WHEN** bei aktivem Override die PWM-Ausgabe fehlerhaft abgeschaltet ist oder ein Kanal Vollausschlag anfordert
- **THEN** bleibt eine abgeschaltete Ausgabe deaktiviert und eine betriebsbereite Ausgabe überschreitet weder ihre Kalibrierung noch die bestehenden PWM-Grenzen

#### Scenario: Neustart mit gespeicherten WLAN-Daten
- **WHEN** das Gerät mit aktiven Overrides und persistenten WLAN-Daten zurückgesetzt wird
- **THEN** bleiben die WLAN-Daten verfügbar, beide Overrides sind deaktiviert und bis zur ersten gültigen NTP-Zeit gelten wieder die automatischen Nullwerte
