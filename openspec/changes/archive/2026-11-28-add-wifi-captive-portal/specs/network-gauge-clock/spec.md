## MODIFIED Requirements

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
