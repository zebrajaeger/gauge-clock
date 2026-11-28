## Why

Dem Projekt fehlt ein baubares Firmware-Grundgerüst für das ESP32 DevKit V1. Eine einheitliche PlatformIO-/Arduino-Konfiguration mit schnellem Upload und lesbaren seriellen Diagnosen schafft die Basis für die spätere Anwendungsentwicklung.

## What Changes

- PlatformIO-Projekt für das ESP32 DevKit V1 mit Arduino-Framework und minimaler Firmware einrichten.
- Upload mit 921600 Baud als hohem Standardwert konfigurieren; einen niedrigeren Wert als Fallback bei Verbindungsproblemen dokumentieren.
- Seriellen Monitor mit 115200 Baud, Zeitstempeln, ANSI-Farbausgabe und ESP32-Exception-/Stacktrace-Decodierung konfigurieren.
- Build-, Upload- und Monitor-Befehle sowie Einschränkungen der hardwareabhängigen Prüfung dokumentieren.
- Generierte Build-Dateien und lokale Entwicklungsartefakte von der Versionsverwaltung ausschließen.

## Capabilities

### New Capabilities

- `esp32-platformio-foundation`: Baubares Arduino-Grundgerüst für das ESP32 DevKit V1 einschließlich schnellem Upload, serieller Diagnose und Entwicklungsdokumentation.

### Modified Capabilities

Keine; es sind noch keine bestehenden Capability-Spezifikationen vorhanden.

## Impact

- Neue Dateien: `platformio.ini`, `src/main.cpp`, `README.md` und `.gitignore` im Projektstamm beziehungsweise Quellverzeichnis.
- Entwicklungsabhängigkeiten: PlatformIO Core, die Espressif32-Plattform, Arduino für ESP32 und die von PlatformIO bereitgestellten Monitorfilter.
- Hardwareprüfungen benötigen ein ESP32 DevKit V1 und eine geeignete USB-Verbindung; ein lokaler Build kann ohne angeschlossene Hardware geprüft werden.
- Keine Anwendungslogik der späteren Uhr, keine zusätzlichen Sensoren, Displays, Netzwerkfunktionen oder eigenen Stacktrace-Werkzeuge.
