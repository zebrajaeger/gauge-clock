# Gauge Clock – analoge WLAN-Uhr

PlatformIO-/Arduino-Projekt für das **DOIT ESP32 DevKit V1** mit zwei
Zeigerinstrumenten für Stunden (0–24) und Minuten (0–60). WLAN/NTP liefert die
Uhrzeit. Der Start wird grün gemeldet, der Status jede Sekunde seriell ausgegeben.

> **Experimentelle Hardware:** Der gewünschte Direktanschluss der 100-µA-
> Instrumente ohne Serienwiderstand besitzt keinen unabhängigen Stromschutz.
> Die Softwarebegrenzung ist keine elektrische Schutzschaltung. Vor Anschluss
> der Instrumente den Abschnitt zur kontrollierten Inbetriebnahme beachten.

## Lokale Konfiguration

### WLAN per Smartphone einrichten

Die Firmware bietet ein lokales Captive Portal. Ohne gespeicherte oder gültige
Build-Zugangsdaten startet es sofort; bei 60 Sekunden anhaltendem WLAN-Ausfall
zusätzlich zur normalen Wiederverbindung. Ein reiner NTP-Ausfall startet kein
Portal. Zum Öffnen bei funktionierendem Netz im seriellen Monitor die Zeile
`wifi setup` senden, zum Abbrechen `wifi cancel` (jeweils mit Zeilenende).

1. Auf der lokalen seriellen Konsole SSID **GaugeClock-XXXXXX** und das zufällige
   gerätespezifische **WPA2-Setup-Passwort** ablesen. Dieses bleibt auf dem Gerät
   gespeichert; sicher notieren. Das Heim-WLAN-Passwort wird nicht ausgegeben.
2. Smartphone mit diesem AP verbinden und trotz „kein Internet“ verbunden bleiben.
   Öffnet sich kein Anmeldefenster, **http://192.168.4.1** manuell aufrufen.
   Automatische Android-/iOS-Erkennung ist clientabhängig; HTTPS/HSTS wird nicht
   abgefangen. VPN, Mobilfunk-Fallback oder Secure DNS können die Erkennung stören.
3. SSID aus der nach Signalstärke sortierten Liste auswählen oder eigene SSID
   eingeben (auch versteckte Netze). Passwort eintragen; für offene Netze leer lassen.
   Es werden 2,4-GHz-Netze unterstützt, kein Enterprise-WLAN oder 5-GHz-only-Netz.
   Neue Scans sind höchstens alle 10 Sekunden möglich. Bei leeren/fehlerhaften
   Scans bleibt die manuelle Eingabe verfügbar.
4. Verbinden und speichern: erst erfolgreiche WLAN-Verbindung **mit IP-Adresse**
   speichert die neuen Daten. NTP muss dazu noch nicht antworten. Falsches Passwort,
   Timeout oder Speicherfehler lassen das Portal offen und erhalten alte Daten.
5. Nach Erfolg schließt das Setup nach 10 Sekunden. Zum normalen WLAN zurückwechseln.

Startpriorität: **gültige NVS-Credentials → lokale Build-Credentials → Setup**.
Ein nicht erreichbares NVS-Netz wird nicht still durch Build-Daten ersetzt.
`config.h` wird nie verändert; Zeitzone, NTP-Server und Kalibrierung bleiben dort.
Ein Neustart verwendet gespeicherte Portal-Daten ohne erneutes Flashen. Bei einem
Firmware-Rollback verwendet die alte Version wieder die Build-Credentials; der
neue NVS-Namespace wird nicht automatisch gelöscht.

Die Oberfläche arbeitet ohne Cloud/CDN und nur über die AP-Schnittstelle.
HTTP ist nicht TLS-verschlüsselt; WPA2 schützt den Funkzugang, daher das individuelle
Setup-Passwort nicht veröffentlichen. Das Portal verwendet Token/Origin-Prüfung,
begrenzte Requests und keine Passwortausgabe über HTTP. NVS ist ohne gesonderte
Flash-/NVS-Verschlüsselung **nicht gegen physischen Flash-Zugriff geschützt**.
Während Scan oder Netzwechsel können AP-Clients wegen des gemeinsamen ESP32-
Funkkanals kurz getrennt werden; erneut verbinden und Status prüfen.
Die bereits synchronisierte Uhr läuft im Portal im Holdover weiter; vor erster
NTP-Synchronisation bleiben die Instrumente null.

### Serielles CLI und Instrumentabgleich

In der **Normalfirmware** ist das CLI im seriellen Monitor mit **115200 Baud,
8N1**, Zeilenende **LF oder CRLF** verfügbar. Jeder Befehl wird erst nach dem
Zeilenende ausgeführt; das Gerät spiegelt Eingaben nicht. Diagnosezeilen laufen
parallel weiter. `help` zeigt die Syntax, `status` den Zeit-/PWM-/WLAN-Zustand,
den Modus jedes Kanals und seine effektiven Instrumentwerte.

```text
help
status
time set 12 30
time hour 24
time minute 60
time auto
wifi set "Testnetz" "Beispielpasswort"
wifi setup
wifi cancel
```

- `time set <hours> <minutes>` setzt beide Instrumente atomar auf feste Werte.
  `time hour <hours>` beziehungsweise `time minute <minutes>` verändert nur
  den Override dieses Kanals; der andere behält seinen bisherigen Modus/Wert.
- Zulässig sind ganze Dezimalzahlen ohne Vorzeichen: **Stunden 0–24**, **Minuten
  0–60**. 24/60 bedeutet kalibrierter Vollausschlag, keine echte Uhrzeit.
  Die PWM-Begrenzung bleibt aktiv; vor Vollausschlag die Hardware-Sicherheit beachten.
- Manuelle Werte bleiben ohne Fortschritt stehen, auch ohne WLAN/NTP. Nicht
  übersteuerte Kanäle folgen weiterhin der Uhr beziehungsweise bleiben ohne
  gültige Zeit null. Änderungen erscheinen beim nächsten sekündlichen Anzeigeupdate.
- `time auto` widerruft beide Overrides. Auch jeder Reset/Neustart vergisst sie:
  **Overrides liegen nur im RAM**. Systemzeit, Zeitzone, NTP und Kalibrierung
  werden nie verstellt; die Uhr läuft im Hintergrund weiter.
- `wifi set "<ssid>" "<password>"` erwartet beide Argumente in doppelten
  Anführungszeichen. Leerzeichen bleiben erhalten; `\"` steht für ein
  Anführungszeichen und `\\` für einen Backslash. Andere Escape-Sequenzen sind
  ungültig. Offenes Netz: `wifi set "Testnetz" ""`.
- Die SSID darf 1–32 Bytes lang sein. WPA-Passwörter müssen 8–63 druckbare
  ASCII-Zeichen oder genau 64 Hexzeichen umfassen. Es gelten dieselben Regeln
  und derselbe NVS-Datensatz wie im Portal; Scan oder laufender Kandidat ergibt
  gegebenenfalls Busy, dann später erneut versuchen.
- `PENDING` bedeutet nur angenommen: Erst nach erfolgreicher Verbindung mit
  IP-Adresse wird das vollständige Paar **persistent gespeichert** und `OK WiFi:
  saved persistently` gemeldet. NTP muss noch nicht funktionieren. Bei Timeout
  (15 Sekunden), Abbruch oder Speicherfehler bleiben alte gespeicherte Daten
  erhalten. Ein Reset vor erfolgreicher Speicherung verwirft den Kandidaten.
  Nach erfolgreicher Speicherung übersteht das Paar einen Reset und hat Vorrang
  vor Build-Credentials; Setup schließt nach zehn Sekunden.
- `wifi setup` öffnet weiterhin das Smartphone-Portal; `wifi cancel` schließt
  Setup und bricht einen laufenden Versuch ab. Bereits gespeicherte Daten werden
  dadurch nicht rückgängig gemacht.

Maximal 256 Eingabebytes pro Zeile (ohne Zeilenende); überlange oder fehlerhafte
Zeilen werden ohne Teilwirkung abgewiesen. Das Gerät gibt WLAN-Passwörter weder
als Echo noch in Status-/Fehlermeldungen aus. **UART ist trotzdem Klartext**:
Terminal-Echo, Zwischenablage, Verlauf und Mitschnitte auf dem PC können das
Passwort enthalten. Nur vertrauenswürdigen lokalen Serial-Zugang verwenden;
auch NVS ist ohne zusätzliche Verschlüsselung nicht gegen Flash-Zugriff geschützt.
Das separate lokale Setup-AP-Passwort wird wie bisher zur Anmeldung angezeigt.
Experiment-Builds sind keine normale CLI-Abgleichfirmware; ihre festen Ausgaben
werden durch Overrides nicht ersetzt.

CLI-Prüfstand: automatisierte Hosttests für Parser, Overrides, PWM-Grenzen und
WLAN-Kandidatenablauf sind in `python tests/run_tests.py` enthalten. Am 06.12.2026
wurde die Normalfirmware nach Freigabe auf COM10 geflasht und mit
`tests/hardware_cli.py` geprüft: Endpunkte 0/24/60, kanalweise/feste Werte,
Widerruf/Reset, reale WLAN-Speicherung und Wiederverbindung nach Neustart sowie
Erhalt funktionierender Daten nach Kandidat-Timeout und Reset vor Speichererfolg.
Abschlusszustand: Automatik, WLAN/NTP gültig, PWM bereit, Setup geschlossen.
Dies ist eine serielle Firmwareprüfung, keine visuelle Zeigerkontrolle oder
elektrische PWM-/Strommessung. Das Skript verwendet vorhandene lokale
Build-Zugangsdaten ausschließlich im Speicher und bestätigt diese persistent;
es verändert keine Host-Netzwerkeinstellungen. Wiederholung nur nach Freigabe
mit der PlatformIO-Python-Umgebung (PySerial), COM10 muss frei sein.

### Portal-Prüfstand (Implementierung)

- Hosttests bestanden: Credential-Record/Version/Längen, Quellenpriorität,
  Verbindungs- und Speicherfehler, Erhalt alter Daten, Retry/Fallback/Cancel,
  10-s-Abschluss, Scan-Sortierung/Deduplizierung und SSID-Byte-Roundtrip.
- Begrenzter HTTP-Parser auf übergroße Header/Body, doppelte Content-Length,
  Transfer-Encoding, unvollständige Bodies, Token/Origin und Form-Escaping geprüft.
- Browser mit ausschließlich erfundenen Daten: Liste/Übernahme, freie SSID,
  Passwort-POST, Token, Fehler-/Erfolgsanzeige und XSS-Textdarstellung erfolgreich;
  mobile Breite 390 px ohne horizontalen Überlauf, keine externen Assets.
- Isolierte Builds ohne `config.h` und mit Dummy-Credentials erfolgreich:
  Flash 946581 / 946633 Byte, RAM jeweils 48476 Byte (Stand vor abschließender
  Startfehler-Retry-Drosselung). Lokale Credentials nicht kopiert oder ausgegeben.
- PC-WLAN vorhanden: Intel AX200, eingeschaltet und unverbunden; Ethernet aktiv.
  Diese Prüfung war nur lesend, keine Host-Verbindung oder Route verändert.
- Nach ausdrücklicher Hardwarefreigabe auf COM10 mit 921600 Baud hochgeladen und
  hash-verifiziert. Finaler lokaler Build: **946777 Byte Flash, 48484 Byte RAM**.
- Reale WPA2-Verbindung vom Intel-AX200-Adapter, HTTP-Seite und Scanliste mit bis
  zu 16 sichtbaren Netzen erfolgreich geprüft. Sortierung/Deduplizierung stimmt.
- HTTP-Captive-Probe liefert die Weiterleitung zur kanonischen Portaladresse.
  Fehlender Token und ungültige Eingaben werden zurückgewiesen. Manuelle Eingabe
  eines nicht vorhandenen Netzes sowie falsches Passwort für das reale Netz
  führen zum Fehlerstatus und lassen das Portal offen.
- Vorhandene lokale WLAN-Daten ausschließlich im Speicher des Testprozesses
  übernommen, nicht ausgegeben: echter Kandidat erfolgreich verbunden und in
  NVS gespeichert, Bestätigung angezeigt, Setup danach automatisch geschlossen.
  Neustart verbindet sich wieder und erreicht NTP-Zeit mit aktiver PWM.
- Holdover-Test: vor Setup synchronisiert, acht gültige Statuszyklen direkt im
  Setup und insgesamt 70 während des Testablaufs; kein PWM-Fehler oder Crash.
  Dies ist eine serielle Ablaufprüfung, keine Oszilloskop-Taktmessung.
- Temporäres Windows-WLAN-Profil entfernt, Adapter wieder getrennt; keine
  IP-/DNS-/Route-/ICS-Einstellungen durch das Testskript geändert. Ethernet und
  die vorhandene VPN-Konfiguration wurden nicht verändert. COM10 freigegeben;
  Firmware läuft normal, Setup geschlossen, reale WLAN-Daten bleiben in NVS.
- **Offen:** DNS-End-to-End über UDP/53 von diesem PC. Bei mehreren Versuchen
  einschließlich expliziter WLAN-Quelladresse trat Timeout auf; temporäre
  ESP32-Diagnose zeigte keinen Paketeingang. Auf dem PC ist NordLynx aktiv;
  VPN-/Firewall-Filterung ist eine mögliche, nicht bewiesene Ursache. Diese
  Einstellungen wurden nicht verändert. Der bounded DNS-Paketparser ist separat
  hostgetestet (gültige A-Antwort, kurze/komprimierte/fehlerhafte Pakete).
- **Nicht geprüft:** automatisches Captive-Fenster auf echtem Android/iOS sowie
  elektrische Instrument-/PWM-Messungen. Manueller HTTP-Zugang ist hardwaregeprüft.

Autorisierte Hardwareprüfung wiederholen mit der PlatformIO-Python-Umgebung:
`python tests/hardware_portal.py` (PySerial erforderlich). Das Skript verwendet
COM10 und ausschließlich einen zuvor unverbundenen Windows-WLAN-Adapter,
erstellt/entfernt sein eigenes Profil und überträgt die vorhandenen Build-Daten
zur echten Persistenzprüfung. Dabei keine Ausgabe um Debug-Dumps von Credentials
erweitern. Bereits vorhandene NVS-Credentials können dadurch bewusst durch die
lokalen Build-Credentials ersetzt werden.

Im Projektstamm die Vorlage kopieren:

```powershell
Copy-Item config.example.h config.h
```

Eine bestehende `config.h` nicht überschreiben. In der Kopie `GAUGE_WIFI_SSID`
und `GAUGE_WIFI_PASSWORD` eintragen, dann neu bauen. `/config.h` steht in
`.gitignore`; `config.example.h` enthält keine echten Zugangsdaten und wird
versioniert. Prüfen mit `git check-ignore config.h`. Bereits getrackte Dateien
werden durch `.gitignore` nicht aus Git entfernt. Zugangsdaten sind im
konfigurierten Firmwareimage enthalten: Images nicht öffentlich weitergeben.

Ohne `config.h` oder bei leerer SSID bleibt das Projekt baubar; WLAN wird nicht
gestartet und beide Instrumentausgänge bleiben null. Offene WLANs sind mit
gesetzter SSID und leerem Passwort möglich. Die Firmware protokolliert keine
Passwörter oder vollständigen Konfigurationsinhalte.

Weitere Einstellungen der Vorlage:

| Einstellung | Wert in der Vorlage |
|---|---|
| `GAUGE_NTP_SERVER` | `pool.ntp.org` |
| `GAUGE_TIMEZONE` | `CET-1CEST,M3.5.0,M10.5.0/3` (Europe/Berlin) |
| `GAUGE_HOURS_FULL_SCALE_PERCENT` | 3.96251678466796875 % (bisher 41550 Ticks bei 20 Bit) |
| `GAUGE_MINUTES_FULL_SCALE_PERCENT` | 4.11052703857421875 % (bisher 43102 Ticks bei 20 Bit) |

Der Vollausschlag wird als Prozentwert mit Nachkommastellen angegeben:
`3.94` bedeutet **3,94 % PWM-Duty**, nicht den normierten Anteil 0,0394.
`float`-, `double`- und ganzzahlige Literale werden intern als `double` verarbeitet.
Die Werte bleiben unabhängig von der Timerauflösung; die Firmware rechnet mit
`floor(percent / 100.0 * 2^bits)` in ganze Ticks um. Abgerundet wird erst bei
dieser Umrechnung; kleinere Werte als ein Tick ergeben null.

Ohne explizite Prozentkonfiguration gilt für jedes Instrument **3,94 %**:
bei 20 Bit 41313 statt der früheren Standardkalibrierung von 41306 Ticks.
Die Vorlage enthält dagegen die oben aufgeführten individuellen Kalibrierwerte.
Gültig sind endliche Werte von **0 bis 7.62939453125 %** einschließlich der Grenzen.
Die Obergrenze entspricht der bisherigen Codegrenze von 80000 Ticks bei 20 Bit,
ist keine sichere elektrische Freigabe und kein Hardware-Stromschutz.
Negative Werte, NaN, Unendlich oder größere Werte deaktivieren beide Ausgänge.
Zum vorsichtigen Kalibrieren nach unten korrigieren; keine automatische
Kalibrierfahrt beim Start.

**Migration einer bestehenden `config.h`:** Die alten Makros
`GAUGE_HOURS_FULL_SCALE` und `GAUGE_MINUTES_FULL_SCALE` entfernen und durch
die neuen Namen mit Suffix `_PERCENT` ersetzen. Alte Tickwerte bei 20 Bit mit
`oldTicks * 100.0 / 1048576.0` umrechnen. Zum Beispiel entsprechen 41306 Ticks
exakt `3.93924713134765625` %. Für die aktuellen Kalibrierwerte gilt:

```cpp
#define GAUGE_HOURS_FULL_SCALE_PERCENT 3.96251678466796875
#define GAUGE_MINUTES_FULL_SCALE_PERCENT 4.11052703857421875
```

Die bisherigen Makros führen auch bei zusätzlich gesetzten neuen Makros zu
einem verständlichen Buildfehler, nicht zu einer stillen Änderung der Einheit.
Die private `config.h` wird nicht automatisch verändert.

## Uhrzeit und Ausgänge

### Instrumentpins konfigurieren

`config.example.h` und die Defaults verwenden **GPIO26 für Stunden** und
**GPIO27 für Minuten**. In der lokalen `config.h` lässt sich dies überschreiben:

```cpp
#define GAUGE_HOURS_PIN 26
#define GAUGE_MINUTES_PIN 27
```

Gemeint sind GPIO-Nummern, keine physischen Headerpositionen. Jede fehlende
Definition verwendet unabhängig ihren Default. **Geänderte Standardbelegung:**
Auch eine vorhandene `config.h` ohne diese Angaben verwendet künftig 26/27.
Für die bisherige Verdrahtung ausdrücklich beide Werte eintragen:

```cpp
#define GAUGE_HOURS_PIN 25
#define GAUGE_MINUTES_PIN 26
```

Vor dem Flashen Konfiguration und tatsächliche Verdrahtung vergleichen;
Umverdrahten nur bei abgeschalteter Versorgung. Vorhandene `config.h` wird
nicht automatisch verändert. Zugelassen sind für das unterstützte klassische
ESP32-Board GPIO4, 13, 14, 16–19, 21–23, 25–27, 32 und 33. Beide Ausgänge
müssen verschieden sein. Unzulässige oder gleiche Pins führen zu einem
Buildfehler ohne stillen Fallback. Flash-, Eingangs-, Boot-Strapping-, UART0-
und D2-Pins sind ausgeschlossen. LEDC-Kanal 0 bleibt Stunden, Kanal 1 Minuten.
Initialisierung, Nullstellung und Fehlerabschaltung verwenden dieselben Pins;
die Firmware meldet die tatsächlich konfigurierte Zuordnung beim Start.

Die Hardwareversuche zum sporadischen Zeigerpendeln, einschließlich
WLAN-/NTP-Stufentest, Beobachtungen und Aussagegrenzen, sind in
[docs/instrument-stability-tests.md](docs/instrument-stability-tests.md)
dokumentiert.

- **Standard GPIO26:** Stundeninstrument, **Standard GPIO27:** Minuteninstrument;
  über die genannten Makros konfigurierbar; je Instrument
  zwischen dem zugehörigen GPIO und GND, Polarität beachten. Kein Anschluss an 5 V.
- Beide LEDC-Kanäle nutzen einen gemeinsamen High-Speed-Timer mit explizitem
  80-MHz-APB-Takt, **20 Bit und nominal 50 Hz**. Initialisierung und Duty-Updates
  werden geprüft. Bei Fehlern werden beide Ausgänge softwareseitig Low gesetzt;
  kein stiller Fallback auf andere Timerwerte.
- Die Anzeige wird sekündlich aktualisiert. Der Stundenzeiger zeigt ausschließlich
  die volle lokale Stunde: `h/24.0`. Von 12:00:00 bis 12:59:59 bleibt er auf 12;
  ab 13:00:00 springt sein Sollwert beim nächsten Anzeigeupdate auf 13, ohne
  zusätzliche Animation. Der Minutenzeiger läuft weiter sekündlich:
  `(m*60+s)/3600`. Bei 12:30 stehen Stunden auf 12/24 und Minuten auf 1/2
  ihres Bereichs. NTP-/Sommerzeitkorrekturen übernehmen direkt die aktuelle
  lokale Stunde, auch rückwärts oder über mehrere Stunden hinweg.
  Beim Tages-/Stundenwechsel springt die jeweilige Anzeige auf null.
- Vor bestätigter erster NTP-Synchronisation dieser Boot-Sitzung bleiben beide
  Ausgänge null. Danach läuft die Systemzeit bei WLAN-Ausfall weiter (Holdover,
  keine garantierte Langzeitgenauigkeit). Neustart erfordert neue Synchronisation.
- WLAN-Verbindungsversuch: 15 Sekunden, danach 30 Sekunden bis zum neuen Versuch.
  NTP meldet nach 30 Sekunden ohne erste Antwort einen Wartestatus und bleibt
  weiter aktiv. Die Schleife blockiert nicht auf WLAN oder NTP.
- Die Standardzeitzone berücksichtigt Sommer-/Winterzeit; NTP-Korrekturen und
  Zeitzonenwechsel werden ohne animierte Übergänge übernommen. Öffentliches
  NTP ist keine authentifizierte Zeitquelle.

## Elektrische Grenzen und kontrollierte Inbetriebnahme

**Änderung vom 01.12.2026:** Auf ausdrücklichen Nutzerwunsch wurde die
Softwareobergrenze für beide Kalibrierwerte auf **80000 Ticks** angehoben.
Der bisherige nominale Modellwert **41306** bleibt der Standard, ist aber
nicht mehr die Validierungsobergrenze. Frühere Angaben zur festen Obergrenze
in dieser Anleitung und den historischen Versuchsberichten beschreiben den
alten Stand. 80000 Ticks entsprechen ca. 7,63 % PWM und im rein resistiven
Modell (3,3 V / 1300 Ohm) ca. 194 µA mittlerem Strom, also nahezu dem
doppelten nominalen Vollausschlagstrom. Dies ist **keine elektrische Freigabe
oder Stromschutzgarantie**. Die temporäre Abgleichversion `manual-full-scale`
wurde nach Abschluss des manuellen Endpunktabgleichs entfernt. Der Normalbetrieb
nutzt die individuellen Kalibrierwerte aus `config.h` und hat keine
Fünf-Minuten-Abschaltung. Historische Versuchsberichte bleiben unverändert.

Bei 100 µA und ca. 1300 Ω beträgt die nominale Vollausschlagspannung **0,13 V**.
Das einfache resistive Modell ergibt bei 3,3 V rund **3,94 % Duty**. Bei einer
20-Bit-Periode werden deshalb alle Ausgaben zusätzlich auf **41306 Ticks**
begrenzt. Das sind nur ungefähr **15,3 Bit nutzbarer Stellbereich**, keine
zugesicherte mechanische Genauigkeit.

**Dauerhaft High entspräche resistiv etwa 2,54 mA, dem 25-fachen
Vollausschlagstrom.** Induktivität, Stromspitzen, thermische Belastung,
Versorgungstoleranzen und induktive Transienten sind nicht ausreichend bekannt.
Auch ein im Mittel passender Strom garantiert keine zulässige Pulsbelastung.
Boot, Reset und Fehlerzustände sind nicht vollständig softwarekontrollierbar.
Hardware-Strombegrenzung bleibt die robuste Empfehlung; dieser Direktaufbau ist
nicht elektrisch freigegeben.

Vor dauerhafter Nutzung kontrolliert prüfen:

1. Instrumente zunächst **abklemmen**. Mit geeigneter Ersatzlast und Oszilloskop
   prüfen: Pins, nominal 50 Hz, Anfangszustand null, keine unerwarteten Pulse
   bei Boot/Reset oder fehlender Konfiguration/NTP. Kein automatischer Sweep.
2. Duty-Limits und beide Fehlerabschaltungen prüfen. Eine erfolgreiche
   Kompilierung bestätigt noch nicht die reale Timerfrequenz oder den Pulsstrom.
3. Vor Anschluss zulässige Pulsbelastung und Schutzbedarf gegen induktive
   Transienten bewerten. Bei ungeklärten Grenzen nicht weiter betreiben.
4. Erst dann vorsichtig mit reduzierter Kalibrierung Stromverlauf, Erwärmung,
   Zeigerruhe und Ausschlag messen; bei Auffälligkeiten abschalten. 50 Hz können
   Zittern/Geräusche verursachen; Frequenz/Auflösung nicht ungeprüft ändern.

Ein Rollback auf ältere Firmware ist nicht automatisch elektrisch sicher;
Instrumente zuvor abklemmen oder deren GPIO-Zustände gesondert überprüfen.

## Voraussetzungen

- PlatformIO Core (geprüft mit **6.2.0**), alternativ PlatformIO IDE für VS Code.
- Fixierte Plattform: **`platformio/espressif32@8.0.0`**; beim geprüften Build
  wurde Arduino-ESP32 **3.3.12** verwendet.
- Beim ersten Build Internetzugang für Plattform, Framework und Toolchain.
- Für Upload und Monitor: Board, USB-Datenkabel und gegebenenfalls ein Treiber
  für den USB-UART-Adapter.
- ANSI-fähiges Terminal, zum Beispiel Windows Terminal oder das VS-Code-Terminal.

Die Befehle im Projektstamm ausführen. Falls `pio` nicht im `PATH` liegt, kann
unter Windows in PowerShell die vorhandene PlatformIO-Installation so aufgerufen
werden (die restlichen Argumente bleiben gleich):

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run -e esp32dev
```

## Build, Upload und Monitor

```sh
pio run -e esp32dev
pio run -e esp32dev -t upload
pio device monitor -e esp32dev
```

`esp32dev` ist zugleich die Standardumgebung. Das Boardprofil ist
`esp32doit-devkit-v1`, das Framework `arduino`. Upload und Monitor verwenden
auf ausdrücklichen Nutzerwunsch **COM10**. Auf einem anderen Rechner den Port
in `platformio.ini` anpassen oder explizit per CLI überschreiben:

```sh
pio device list
pio run -e esp32dev -t upload --upload-port COM5
pio device monitor -e esp32dev --port COM5
```

`COM5` ist nur ein Beispiel für das Überschreiben des konfigurierten COM10. Den Monitor vor dem
Upload schließen; mit **Strg+C** beenden. Nach dem Öffnen des Monitors am Board
**EN/Reset** drücken, um die Startmeldung erneut zu sehen.

### Uploadrate

Standard ist **921600 Baud** – ein hoher üblicher Wert, keine garantierte
Höchstgeschwindigkeit für jeden USB-UART-Adapter. Bei Verbindungsfehlern in
`platformio.ini` den Wert `upload_speed` zunächst auf **460800**, nötigenfalls
auf **115200** reduzieren und den Upload erneut starten. Die Monitorrate bleibt
unabhängig davon **115200 Baud**. Auch Datenkabel, Treiber und Port prüfen;
bei Bootloader-Verbindungsproblemen kann das Halten der BOOT-Taste während
des Verbindungsaufbaus helfen.

## Serielle Diagnose

Die Filter werden in dieser Reihenfolge angewendet:

1. **`esp32_exception_decoder`** übersetzt Adressen aus ESP32-Exception-/Backtrace-
   Ausgaben mithilfe des passenden ELF in Funktionsnamen und, sofern vorhanden,
   Quellpositionen.
2. **`time`** ergänzt lokale Empfangszeitstempel des Entwicklungsrechners
   (`HH:MM:SS.mmm`), keine Uhrzeit vom ESP32.
3. **`direct`** lässt ANSI-Sequenzen der Firmware zum Terminal durch. Die
   Startmeldung enthält Grün und eine anschließende Reset-Sequenz. Ungefärbte
   Meldungen werden nicht automatisch eingefärbt.

PlatformIO Core 6.2.0 unterstützt den früheren `colorize`-Filter nicht mehr.
Deshalb wird bewusst `direct` verwendet; kein zusätzlicher `default`-Filter,
der Escape-Sequenzen verändern würde. Falls Farben fehlen, ein ANSI-fähiges
Terminal verwenden und die Filter nicht mit `--raw` umgehen.

### Passendes ELF für Stacktraces

Der Decoder benötigt **`.pio/build/esp32dev/firmware.elf` aus genau dem Build,
der auf dem Board läuft**. Nach Änderungen neu bauen und hochladen; für spätere
Fehleranalysen die zugehörige ELF-Datei zusammen mit der geflashten Firmware
archivieren. `.pio/` ist absichtlich nicht versioniert. Ein fremdes ELF kann
falsche Symbole liefern. Der Filter erzeugt selbst keinen Crash oder Backtrace.

Der normale Release-Build liefert in der geprüften Konfiguration auflösbare
Symbole. PlatformIO empfiehlt beim Monitorstart gegebenenfalls einen Debug-Build
für zusätzliche Details. Bei Bedarf `build_type = debug` in der Umgebung
ergänzen, neu bauen und **diesen Build erneut flashen**, bevor seine ELF-Datei
zur Analyse verwendet wird. Die reguläre Firmware enthält keinen Testabsturz.

## Prüfung der neuen Uhr-Firmware

### Nachträglicher Hardwaretest mit lokaler Konfiguration

Am 28.11.2026 nach Nutzerfreigabe und Bestätigung abgetrennter Instrumente:
Upload auf COM10 mit 921600 Baud erfolgreich, alle Images hash-verifiziert.
WLAN-Verbindung erfolgreich; erste NTP-Synchronisation nach ungefähr 32 Sekunden,
anschließend fünf fortlaufende lokale Uhrzeitmeldungen beobachtet. Keine
Zugangsdaten ausgegeben und kein Crash erkannt.

**Beim ersten Test aufgetretener, inzwischen korrigierter Fehler:** LEDC-Initialisierung mit 20 Bit / nominal 50 Hz wurde als
erfolgreich gemeldet, aber das erste Duty-Update nach einer Sekunde schlug fehl.
Die Firmware deaktivierte daraufhin beide Ausgänge bis zum Neustart, wie für
Fehlerfälle vorgesehen. Ursache: `ledc_set_duty_and_update()` benötigt einen
installierten Fade-Service. Da nur `loop()` schreibt und keine Fades verwendet
werden, nutzt die Korrektur `ledc_set_duty()` plus `ledc_update_duty()` mit
getrennter Fehlerprüfung und Fehlernamen in der Diagnose. Regressionstests
decken Fehler beider Schritte und gemeinsame Abschaltung ab.

Erneuter Upload auf COM10 erfolgreich und hash-verifiziert. Im anschließenden
Hardwaretest wurden 44 Statuszyklen beobachtet: zunächst Duty null vor NTP,
anschließend 12 Zyklen mit gültiger lokaler Zeit und `PWM: ready`. WLAN und NTP
funktionierten, kein Duty-Update-Fehler und kein Crash. Die APIs akzeptieren somit
die 20-Bit-/50-Hz-Konfiguration und Updates auf dem realen ESP32. Das ersetzt
keine Oszilloskop-/Strommessung und keine Instrumentprüfung; Instrumente weiterhin
erst nach der kontrollierten elektrischen Vorabmessung anschließen.
COM10 wurde geschlossen; die korrigierte Firmware bleibt mit aktiver PWM laufen.

### Ursprüngliche Implementierungsprüfungen

Prüfstand: 28.11.2026. Kein Upload dieser Uhr-Firmware und keine Ansteuerung
angeschlossener Instrumente während der Implementierung.

- Host-C++-Tests erfolgreich: Zeitabbildung, 100001 monotone Duty-Testpunkte,
  NaN/Inf, Kalibriergrenzen, PWM-Fehlerabschaltung und Netzwerk-/SNTP-Zustände
  mit Test-Doubles einschließlich Retry-Zeiten und `millis()`-Überlauf.
- POSIX-Zeitzonenregel für Winter UTC+1 / Sommer UTC+2 mit MSYS2 geprüft.
- Zwei isolierte ESP32-Builds erfolgreich, ohne lokale Konfiguration und mit
  erfundenen Test-Credentials. Dabei wurde keine lokale `config.h` gelesen oder
  verändert; temporäre Firmwareimages wurden entfernt.
- Ohne Konfiguration: Flash **903777 Byte**, RAM **47492 Byte**.
  Mit Testkonfiguration: Flash **903817 Byte**, RAM **47492 Byte**.
- Ignore-Regel, Versionierbarkeit der Vorlage, geheimnisfreie Anwendungslogs
  und Erhalt von COM10/Uploadrate/Monitorfiltern geprüft.
- **Offen:** reale 20-Bit-/50-Hz-Timerfunktion, elektrische Messungen,
  Instrumentverhalten und echte WLAN-/NTP-Synchronisation. Test-Doubles ersetzen
  weder Messungen noch End-to-End-Netzwerktests.

Tests erneut ausführen (C++17-Compiler erforderlich, auf diesem Rechner MSYS2):

```sh
python tests/run_tests.py
python tests/check_builds.py
```

Bei Bedarf `--compiler` beziehungsweise `--pio` mit dem lokalen Programmpfad
angeben. Der POSIX-Zeitzonentest verwendet unter Windows MSYS2 `date`; ohne
POSIX-Unterstützung wird der Python-Zeitzonentest ausdrücklich übersprungen.

## Frühere Hardwareprüfung des Grundgerüsts

Prüfstand: 28.11.2026, Windows, PlatformIO Core 6.2.0. Die folgenden Ergebnisse
betreffen ausschließlich das vorherige Grundgerüst ohne Instrumentansteuerung,
nicht die neue WLAN-/PWM-Firmware.

- Build mit Espressif32 8.0.0 / Arduino-ESP32 3.3.12 erfolgreich;
  `firmware.elf` und `firmware.bin` wurden erzeugt.
- Flash: **265332 / 1310720 Byte (20,2 %)**;
  RAM: **22116 / 327680 Byte (6,7 %)**.
- Aufgelöste PlatformIO-Konfiguration, Filterregistrierung, Portautomatik,
  Ignore-Regeln und Übereinstimmung der README-Befehle wurden geprüft.
- Offline-Test der vollständigen Filterkette erfolgreich: Ein synthetischer
  Backtrace mit einer Adresse aus diesem ELF wurde zu `setup()` in
  `src/main.cpp:3` aufgelöst, Zeitstempel wurden ergänzt und ANSI-Grün sowie
  Reset-Sequenz unverändert durchgelassen. Es wurde kein echter Crash ausgelöst.
- Hardwareupload auf dem vom Nutzer bestätigten **COM10** erfolgreich mit
  **921600 Baud**, einschließlich Hash-Verifikation aller geschriebenen Images.
  Erkannt wurde ein **ESP32-D0WD-V3, Revision 3.1** über den CH340-Adapter.
- Serieller Hardwaretest mit **115200 Baud** und den drei konfigurierten
  PlatformIO-Filtern erfolgreich: nach Reset Startmeldung und acht Lebenszeichen
  über ungefähr acht Sekunden empfangen. Zeitstempel wurden ergänzt; ANSI-Grün
  und Reset-Sequenz blieben bis zur Ausgabe erhalten. Der Test lief zeitbegrenzt
  über PySerial mit den tatsächlichen PlatformIO-Monitorfiltern, nicht als
  interaktive CLI-Sitzung; COM10 wurde danach geschlossen. Die sichtbare
  Farbdarstellung im Terminal des Nutzers ist dadurch nicht visuell geprüft.
- Der Decoder löste auch eine Adresse aus der realen Bootausgabe auf. Das ist
  kein Crash: Der Filter analysiert ebenfalls andere passende Hexadressen.
  Ein echter Exception-/Crash-Backtrace wurde nicht provoziert und bleibt ungeprüft.

Für die Hardwareabnahme:

1. Board anschließen und den Port mit `pio device list` bestimmen.
2. Firmware mit 921600 Baud hochladen; bei Bedarf den dokumentierten Fallback
   verwenden und die tatsächlich zuverlässige Rate festhalten.
3. Monitor öffnen und EN/Reset drücken: grüne Startmeldung, Zeitstempel und
   sekündliche Lebenszeichen bei 115200 Baud prüfen.
4. Einen tatsächlich aufgetretenen Backtrace mit dem zugehörigen ELF prüfen.
   Ein synthetischer Offline-Test ersetzt keinen echten Crash-/UART-Test.
