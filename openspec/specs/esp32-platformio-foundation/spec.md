# ESP32 PlatformIO Foundation

## Purpose

Ein baubares Arduino-Grundgerüst für das ESP32 DevKit V1 mit schnellem Upload, serieller Diagnose und dokumentiertem Entwicklungsablauf bereitstellen.

## Requirements

### Requirement: Baubares Arduino-Projekt für ESP32 DevKit V1

Das Projekt SHALL eine Standardumgebung `esp32dev` in `platformio.ini` mit der Espressif32-Plattform, dem Board `esp32doit-devkit-v1` und dem Framework `arduino` bereitstellen. Die Plattformversion SHALL nach erfolgreicher Build-Prüfung exakt fixiert sein. Die Firmware SHALL ohne angeschlossene Hardware baubar sein und Arduino-Einstiegspunkte `setup()` und `loop()` enthalten.

#### Scenario: Firmware ohne Board bauen
- **WHEN** ein Entwickler mit installiertem PlatformIO und verfügbaren Toolchain-Abhängigkeiten `pio run -e esp32dev` im Projektstamm ausführt
- **THEN** wird die Firmware erfolgreich für das ESP32 DevKit V1 gebaut und `.pio/build/esp32dev/firmware.elf` erzeugt

### Requirement: Schneller Upload mit dokumentiertem Fallback

Das Projekt SHALL `upload_speed = 921600` als Standard konfigurieren und niedrigere Uploadraten von `460800` und `115200` als manuell einstellbaren Fallback dokumentieren. Auf ausdrücklichen Nutzerwunsch SHALL es `upload_port = COM10` und `monitor_port = COM10` konfigurieren; die Ports bleiben per CLI überschreibbar.

#### Scenario: Standardupload starten
- **WHEN** ein kompatibles Board angeschlossen ist und `pio run -e esp32dev -t upload` gestartet wird
- **THEN** wird der Upload mit der konfigurierten Baudrate von 921600 angefordert

#### Scenario: Instabile schnelle Verbindung behandeln
- **WHEN** der Upload über die konkrete USB-Verbindung mit 921600 Baud fehlschlägt
- **THEN** beschreibt die README die Reduzierung von `upload_speed` auf 460800 beziehungsweise 115200 und die Wiederholung des Uploads

### Requirement: Zeitstempel und farbige serielle Ausgabe

Die Firmware SHALL Serial mit 115200 Baud initialisieren und eine Startmeldung sowie periodische Lebenszeichen ausgeben. Der PlatformIO-Monitor SHALL ebenfalls 115200 Baud sowie die Filter `esp32_exception_decoder`, `time` und `direct` in dieser Reihenfolge konfigurieren. Der Monitor SHALL ANSI-Farbsequenzen unverändert zum Terminal durchlassen. Eine Startmeldung SHALL ANSI-Farbe einschließlich Reset-Sequenz zur sichtbaren Farbprüfung enthalten.

#### Scenario: Laufende Firmware im Monitor beobachten
- **WHEN** die Firmware auf dem Board läuft und `pio device monitor -e esp32dev` in einem ANSI-fähigen Terminal geöffnet wird und anschließend ein Board-Reset erfolgt
- **THEN** sind Startmeldung und periodische Lebenszeichen lesbar, die Ausgabe erhält Zeitstempel und die farbige Startmeldung wird ohne sichtbare Escape-Zeichen dargestellt

### Requirement: ESP32-Exception-Decodierung

Der Monitor SHALL vorhandene ESP32-Exception-/Backtrace-Ausgaben über `esp32_exception_decoder` mit dem zur laufenden Firmware passenden ELF der Umgebung `esp32dev` decodieren können. Die Dokumentation SHALL auf die notwendige Übereinstimmung zwischen Firmware und ELF hinweisen. Die reguläre Firmware SHALL keinen absichtlich ausgelösten Absturz enthalten.

#### Scenario: Passenden Backtrace decodieren
- **WHEN** der Monitor einen gültigen ESP32-Backtrace empfängt und das passende ELF mit Symbolinformationen in `.pio/build/esp32dev/firmware.elf` verfügbar ist
- **THEN** werden auflösbare Adressen in Funktionsnamen und bei vorhandenen Zeileninformationen in Quellpositionen übersetzt

### Requirement: Nachvollziehbarer Entwicklungsablauf

Die README SHALL Voraussetzungen, die getestete Plattformversion, Build-, Upload- und Monitor-Befehle, optionale Portauswahl sowie Upload-Fallbacks beschreiben. `.gitignore` SHALL `.pio/` und verwendete rein lokale IDE-Artefakte ausschließen, ohne Quellcode oder OpenSpec-Artefakte auszuschließen. Prüfberichte SHALL zwischen tatsächlich ausgeführten Build-Prüfungen und hardwareabhängigen Prüfungen unterscheiden.

#### Scenario: Neues Checkout verwenden
- **WHEN** ein Entwickler das Projekt anhand der README einrichtet
- **THEN** findet er die erforderlichen Befehle für Build, Upload und Monitor sowie Hinweise zu Portauswahl, Uploadproblemen und passenden ELF-Dateien

#### Scenario: Prüfung ohne angeschlossene Hardware dokumentieren
- **WHEN** die Implementierung ohne verfügbares Board geprüft wird
- **THEN** wird das tatsächliche Build-Ergebnis festgehalten und Upload, sichtbare Monitorfunktionen sowie echte Backtrace-Decodierung werden nicht als hardwareseitig erfolgreich getestet ausgegeben
