## Context

Das Projekt enthält bisher nur Planungs- und Werkzeugkonfiguration, aber keine Firmware. Zielhardware ist ein ESP32 DevKit V1. Das Grundgerüst muss ohne angeschlossene Hardware baubar sein; Upload und serielle End-to-End-Diagnose erfordern dagegen das reale Board. Motivation und Umfang stehen in `proposal.md`, die Abnahmekriterien in `specs/esp32-platformio-foundation/spec.md`.

## Goals / Non-Goals

**Goals:**
- Ein direkt nutzbares PlatformIO-Projekt mit Arduino-Einstiegspunkten bereitstellen.
- Eine hohe übliche Uploadrate und hilfreiche serielle Diagnose voreinstellen.
- Build, Upload, Monitor und einen Fallback bei Uploadproblemen nachvollziehbar dokumentieren.

**Non-Goals:**
- Noch keine Uhr-, Display-, Sensor-, WLAN- oder sonstige Anwendungslogik implementieren.
- Keine eigene Monitor-Erweiterung, kein JTAG-Debugging und kein automatischer Crash im normalen Firmwarebetrieb.
- Keine feste COM-Port-Zuweisung oder unbelegte Zusicherung einer auf jedem USB-Adapter maximalen Baudrate.

## Decisions

### PlatformIO mit explizitem Boardprofil

`platformio.ini` definiert die Standardumgebung `esp32dev` mit `platform = espressif32`, `board = esp32doit-devkit-v1` und `framework = arduino`. Der Umgebungsname ist bewusst vom exakten Board-Identifier getrennt. Ein generisches Boardprofil oder ESP-IDF statt Arduino würde die Vorgabe weniger genau abbilden. Bei der Implementierung wird eine verfügbare stabile Espressif32-Version ausgewählt, im erfolgreichen Build geprüft und exakt fixiert; die getestete Version wird dokumentiert. Zusätzliche Bibliotheken werden nicht benötigt.

### Hoher Uploadstandard mit manuellem Fallback

`upload_speed = 921600` ist ein hoher üblicher Wert für diese Boardklasse. Noch höhere Werte werden ohne Messung am konkreten USB-UART-Adapter nicht als verlässlich angenommen. Bei Fehlern kann der Nutzer den Wert vorübergehend auf `460800`, bei Bedarf `115200`, reduzieren. Kein automatisches Retry-Skript. Auf nachträglichen ausdrücklichen Nutzerwunsch werden Upload- und Monitorport auf `COM10` gesetzt. Nutzer können die Ports weiterhin per CLI überschreiben.

### Monitorfilter statt eigener Diagnosewerkzeuge

`monitor_speed = 115200` stimmt mit `Serial.begin(115200)` überein. `monitor_filters` enthält in dieser Reihenfolge `esp32_exception_decoder`, `time` und `direct`: Der Decoder erhält zunächst die ursprüngliche Geräteausgabe, anschließend folgen Zeitstempel. `direct` lässt die ANSI-Farbsequenzen der Firmware unverändert zum Terminal durch; ein kurzer ANSI-farbiger Starttext mit Reset-Sequenz erlaubt eine sichtbare Prüfung. PlatformIO Core 6.2.0 entfernt den ursprünglich geplanten Filter `colorize` ausdrücklich aus der Registrierung. Die vom Nutzer bestätigte Alternative ist deshalb `direct`, nicht eine eigene Monitor-Erweiterung. Es wird kein zusätzliches `default`-Filter zum Entfernen der ANSI-Sequenzen konfiguriert. Ungefärbte Firmwaretexte werden nicht automatisch eingefärbt.

Die Decodierung verwendet das zur laufenden Firmware passende ELF aus `.pio/build/esp32dev/firmware.elf`. Sie erzeugt keinen Stacktrace selbst, sondern übersetzt vorhandene ESP32-Exception-Ausgaben in Symbole und, soweit Debug-Informationen vorliegen, Quellpositionen. Die Prüfung erfolgt mit passendem Trace und ELF oder einem kontrollierten temporären Hardwaretest; ein absichtlicher Absturz bleibt nicht in der regulären Firmware. Ein pauschaler Debug-Build ist dafür nicht erforderlich; die Symbolauflösung wird bei der Implementierung geprüft.

### Minimale Firmware und Dokumentation

`src/main.cpp` bindet `Arduino.h` ein, initialisiert Serial in `setup()` und meldet den erfolgreichen Start. `loop()` gibt in moderatem Abstand eine Lebenszeichenmeldung aus und gibt mit `delay()` Rechenzeit ab. Es werden keine Board-LED-Pins angenommen. Die README enthält Voraussetzungen, die fixierte Plattformversion sowie `pio run -e esp32dev`, `pio run -e esp32dev -t upload` und `pio device monitor -e esp32dev`, Portauswahl und Upload-Fallback. `.gitignore` ignoriert mindestens `.pio/` und rein lokale IDE-Artefakte, aber keine Projektquellen oder OpenSpec-Dateien.

## Risks / Trade-offs

- [921600 Baud ist abhängig von Kabel und USB-UART-Adapter] → Niedrigere Werte dokumentieren; Höchstgeschwindigkeit nicht ohne Hardwaremessung behaupten.
- [Farben hängen vom Terminal ab] → ANSI-fähiges Terminal verwenden und Filterkette mit farbigem Starttext prüfen.
- [Ein fremdes ELF liefert falsche Stacktrace-Symbole] → Monitor für dieselbe Umgebung starten und exakt das zur geflashten Firmware gehörende ELF aufbewahren.
- [Hardware ist bei der Umsetzung eventuell nicht verfügbar] → Build und Konfiguration unabhängig prüfen; Upload, Farben und echte Trace-Decodierung ausdrücklich als ungeprüft kennzeichnen, solange keine End-to-End-Prüfung stattfand.
- [Plattform-Downloads benötigen Netzwerkzugriff] → PlatformIO-Voraussetzungen und die erfolgreich geprüfte Plattformversion dokumentieren.

## Migration Plan

Es gibt keine bestehende Firmware oder Datenmigration. Zuerst Konfiguration und Grundgerüst hinzufügen, dann lokal bauen und anschließend die optional verfügbaren Hardwareprüfungen durchführen. Ein Rollback entfernt ausschließlich die mit diesem Change neu eingeführten Implementierungsdateien beziehungsweise Änderungen; vorhandene Projekt- und Planungsdateien bleiben erhalten.

## Open Questions

Keine blockierenden fachlichen Fragen. Die konkrete stabile Plattformversion wird beim ersten erfolgreichen Build festgehalten. COM-Port und zuverlässige Uploadrate des realen Adapters werden erst bei einer Hardwareprüfung ermittelt.
