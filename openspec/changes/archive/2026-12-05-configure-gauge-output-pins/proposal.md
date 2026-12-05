## Why

Die Instrumentausgänge sind bislang fest auf GPIO25/GPIO26 verdrahtet und lassen sich nicht über die bestehende Konfiguration an einen anderen Aufbau anpassen. Stunden- und Minutenpin sollen wie Kalibrierung und Netzwerkeinstellungen zentral konfigurierbar sein.

## What Changes

- `GAUGE_HOURS_PIN` und `GAUGE_MINUTES_PIN` in `config.example.h` und als überschreibbare Defaults in `src/settings.h` anbieten.
- **BREAKING:** Neue Defaults sind GPIO26 für Stunden und GPIO27 für Minuten, auch für bestehende lokale Konfigurationen ohne explizite Pinangaben. Alte Verdrahtung erfordert explizit 25/26 oder ein Umverdrahten bei abgeschalteter Versorgung.
- Initialisierung, frühe Nullstellung, Fehlerabschaltung und Diagnose verwenden einheitlich die konfigurierten Pins, keine versteckten alten GPIO-Konstanten.
- Ungeeignete, reservierte oder gleiche Pins werden vor Hardwarezugriff beim Build abgelehnt; kein stiller Pin-Fallback.
- Tests und aktuelle Anleitung auf konfigurierbare Belegung umstellen; bestehende lokale `config.h` und Zugangsdaten nicht überschreiben.
- Stunden-/Minutenabbildung, individuelle Kalibrierung, 80000-Tick-Obergrenze und 20 Bit/50 Hz bleiben unverändert.

## Capabilities

### New Capabilities

Keine.

### Modified Capabilities

- `pwm-gauge-output`: Konfigurierbare statt fest verdrahteter LEDC-Ausgangspins mit neuen Defaults, sicherer Validierung und einheitlichem Fehlerpfad.

## Impact

Betroffen: `config.example.h`, `src/settings.h`, `src/gauge_logic.h`, `src/esp_pwm.*`, Diagnose in `src/main.cpp`, Host-/Buildtests und README. Alle vorhandenen Experimentumgebungen, die den gemeinsamen Treiber verwenden, übernehmen dieselbe Belegung. Keine neuen Abhängigkeiten, NVS-Daten oder Laufzeit-Bedienoberflächen. Historische Versuchsberichte behalten ihre damaligen Pinangaben. Nur Planung in diesem Schritt; kein Flashen oder Ändern der lokalen Konfiguration.
