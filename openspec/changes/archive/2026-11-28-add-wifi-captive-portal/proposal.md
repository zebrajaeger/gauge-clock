## Why

WLAN-Zugangsdaten sollen direkt am Smartphone eingerichtet werden können, ohne `config.h` zu bearbeiten und Firmware neu zu flashen. Ein Captive Portal macht die Uhr auch nach einem WLAN-Wechsel selbstständig konfigurierbar.

## What Changes

- Setup-Access-Point mit mobilfreundlicher Einstellungsseite und Captive-DNS/HTTP-Erkennung bereitstellen; manueller Zugang über `http://192.168.4.1` bleibt möglich.
- Erkannte 2,4-GHz-SSIDs absteigend nach Signalstärke anzeigen, manuelle Eingabe auch versteckter SSIDs sowie Passwort und erneute Suche anbieten.
- Zugangsdaten zunächst testen und erst nach erfolgreicher WLAN-Verbindung mit IP-Adresse dauerhaft in NVS speichern; Fehler im Portal anzeigen, bisherige gültige Daten behalten.
- Portal ohne nutzbare Credentials sofort und nach 60 Sekunden durchgehender WLAN-Nichterreichbarkeit automatisch starten; Wiederverbindung und NTP/Holdover beibehalten.
- Setup bei funktionierendem WLAN lokal per seriellem Kommando `wifi setup` öffnen; nach erfolgreicher Einrichtung Portal nach kurzer Bestätigung schließen.
- **Verhaltensänderung:** Ohne `config.h` startet künftig ein Setup-AP statt vollständig deaktiviertem WLAN. NVS-Credentials haben Vorrang vor optionalen Build-Zeit-Credentials; `config.h` bleibt ignoriert und wird nicht verändert.
- Sicheren Setup-Zugang mit gerätespezifischem WPA2-Passwort, Eingabevalidierung und Schutz vor Credential-Ausgabe vorsehen.
- Automatisierte Tests und Hardware-/Browserprüfplan ergänzen; für die Abnahme darf die WLAN-Schnittstelle dieses per LAN angebundenen PCs verwendet werden.

## Capabilities

### New Capabilities

- `wifi-captive-portal`: Lokaler Setup-AP, Captive-Erkennung, mobile SSID-Auswahl und Verbindungstest mit persistenter Speicherung.

### Modified Capabilities

- `network-gauge-clock`: Credential-Quellenauswahl sowie Netzwerkverhalten ohne Konfiguration und nach anhaltendem WLAN-Ausfall um Portalbetrieb erweitern. NTP, Zeitabbildung und PWM-Grenzen bleiben unverändert.

## Impact

- Firmware: neue Portal-/Credential-Module und Integration in `src/main.cpp`, `src/network_clock.h` und zugehörige Tests.
- Bestehende Arduino-Bibliotheken `WebServer`, `DNSServer`, `Preferences` und WiFi verwenden; keine externe Cloud oder zusätzliche Webbibliothek geplant.
- Kleine, lokal eingebettete Oberfläche ohne CDN; kein Dateisystem-Upload nötig. Flash-/RAM-Verbrauch wird gegen das bestehende Boardprofil geprüft.
- Credentials liegen zusätzlich persistent auf dem ESP32; NVS ohne gesonderte Verschlüsselung schützt nicht gegen physischen Flash-Zugriff.
- Host-WLAN-Tests dürfen LAN, Default-Route, DNS, gespeicherte Fremdprofile und Internetfreigabe nicht verändern. Kein Auslesen vorhandener WLAN-Passwörter des PCs.
