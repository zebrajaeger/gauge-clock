## Why

Das vorhandene ESP32-Grundgerüst soll zu einer Uhr mit zwei analogen Zeigerinstrumenten werden. WLAN/NTP liefert die Uhrzeit; hochauflösende PWM stellt Stunden im 24-Stunden-Format und Minuten dar.

## What Changes

- Zwei Instrumente mit nominal 100 µA Vollausschlag und etwa 1300 Ω Innenwiderstand über separate LEDC-Kanäle an GPIO25 und GPIO26 ansteuern.
- Zunächst 20 Bit bei 50 Hz mit expliziter 80-MHz-APB-Taktquelle versuchen; keine stille Reduzierung von Auflösung oder Änderung der Frequenz bei Initialisierungsfehlern.
- Den ausdrücklich gewünschten Direktanschluss ohne Serienwiderstand als experimentell behandeln: nominal auf etwa 3,94 % Duty begrenzen, Fehlerzustände softwareseitig auf null setzen und fehlenden hardwareseitigen Schutz klar dokumentieren.
- Lokale Uhrzeit per WLAN/NTP beziehen, mit konfigurierbarer Zeitzone und Standard für Deutschland einschließlich Sommerzeit. Stunden und Minuten einschließlich ihrer Unterteilungen kontinuierlich abbilden.
- Ignorierte `config.h` im Projektstamm für WLAN-Zugangsdaten und Einstellungen vorsehen; kopierbare, versionierte `config.example.h` ohne echte Zugangsdaten bereitstellen. Ohne lokale Konfiguration bleibt der Build möglich, aber Netz und Instrumentausgabe deaktiviert.
- Tests für Zeitabbildung, Duty-Begrenzung, Fehlerfälle und Konfigurationsschutz sowie Inbetriebnahmehinweise ergänzen.

## Capabilities

### New Capabilities

- `pwm-gauge-output`: Zwei hochauflösende, begrenzte LEDC-Ausgänge mit experimentellem Direktanschluss und dokumentierter Kalibrierung.
- `network-gauge-clock`: NTP-Uhr mit 24-Stunden-/Minutenabbildung, Zeitzone, Wiederverbindung und lokaler, nicht versionierter Konfiguration.

### Modified Capabilities

Keine. Die Anforderungen an Build, COM10, Uploadrate und serielle Diagnose aus `esp32-platformio-foundation` bleiben erhalten.

## Impact

- Firmware: `src/main.cpp` und kleine Module für PWM, Zeitabbildung und Verbindungszustand; vorhandenes PlatformIO-Profil bleibt erhalten.
- Konfiguration und Dokumentation: `config.example.h`, `.gitignore`, README und gegebenenfalls Include-Pfad in `platformio.ini`; lokale `config.h` wird nicht erzeugt oder mit echten Zugangsdaten befüllt.
- Verwendet Arduino-WiFi/SNTP und ESP-IDF-LEDC aus der vorhandenen Plattform, ohne zusätzliche Fremdbibliothek oder eigenen Webserver.
- Elektrisches Risiko: 3,3 V / 1300 Ω entsprechen resistiv etwa 2,54 mA bei dauerhaft High, rund dem 25-fachen Vollausschlagstrom. PWM-Stromspitzen, Spuleninduktivität und Erwärmung sind nicht ausreichend charakterisiert; Software ist keine unabhängige Strombegrenzung.
- Kein automatischer Upload oder Sweep an angeschlossenen Instrumenten während der Implementierung; elektrische Inbetriebnahme erfolgt gesondert und kontrolliert.
