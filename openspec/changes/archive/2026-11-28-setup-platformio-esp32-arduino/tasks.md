## 1. PlatformIO-Konfiguration

- [x] 1.1 PlatformIO-Verfügbarkeit prüfen und eine verfügbare stabile Espressif32-Version für den anschließenden Build auswählen.
- [x] 1.2 `platformio.ini` mit der Standardumgebung `esp32dev`, `board = esp32doit-devkit-v1`, Arduino-Framework und exakt fixierter Plattformversion anlegen.
- [x] 1.3 Upload mit 921600 Baud und Monitor mit 115200 Baud konfigurieren; keine festen COM-Ports hinterlegen.
- [x] 1.4 Monitorfilter `esp32_exception_decoder`, `time` und `direct` in dieser Reihenfolge einrichten (bestätigte Alternative zum nicht verfügbaren `colorize`).
- [x] 1.5 `.gitignore` für `.pio/` und tatsächlich verwendete lokale IDE-Artefakte ergänzen, ohne Projektquellen oder OpenSpec-Dateien auszuschließen.

## 2. Firmware-Grundgerüst

- [x] 2.1 `src/main.cpp` mit `Arduino.h`, `setup()` und `loop()` anlegen; Serial mit 115200 Baud starten.
- [x] 2.2 Eine ANSI-farbige Startmeldung mit Reset-Sequenz und periodische Lebenszeichen mit moderatem Intervall und `delay()` ergänzen; keine LED-Pins oder weitere Peripherie voraussetzen.

## 3. Entwicklungsdokumentation

- [x] 3.1 README mit Hardware, PlatformIO-Voraussetzungen, fixierter Plattformversion sowie Build-, Upload- und Monitor-Befehlen für `esp32dev` erstellen.
- [x] 3.2 Optionale CLI-Portauswahl und das manuelle Reduzieren von `upload_speed` auf 460800 beziehungsweise 115200 bei Uploadproblemen beschreiben.
- [x] 3.3 Zeitstempel, ANSI-fähiges Terminal, Exception-Decoder und das notwendige passende ELF unter `.pio/build/esp32dev/firmware.elf` erklären; Hardwareprüfschritte dokumentieren.

## 4. Validierung

- [x] 4.1 `pio run -e esp32dev` ohne angeschlossenes Board ausführen, erfolgreichen Build und erzeugtes ELF prüfen und die tatsächlich verwendete Plattformversion festhalten.
- [x] 4.2 Die aufgelöste PlatformIO-Konfiguration auf Board, Framework, Standardumgebung, Baudraten und Monitorfilter prüfen; Ignore-Regeln und README-Befehle gegen die Implementierung abgleichen.
- [x] 4.3 Wenn Hardware verfügbar ist, Upload mit 921600 Baud und nach Reset die Zeitstempel, Farben und Lebenszeichen prüfen; andernfalls diese Prüfungen mit Begründung ausdrücklich als nicht durchgeführt dokumentieren. (Nach Nutzerbestätigung COM10 erfolgreich mit 921600 Baud geflasht und verifiziert; bei 115200 Baud mit echten PlatformIO-Filtern Startmeldung, acht Lebenszeichen, Zeitstempel und ANSI-Sequenzen geprüft. Visuelle Terminaldarstellung nicht geprüft.)
- [x] 4.4 Mit passendem Trace und ELF oder einem kontrollierten temporären Hardwaretest die Exception-Decodierung prüfen; ohne geeignete Testmöglichkeit die ausstehende Prüfung explizit dokumentieren. Keinen absichtlichen Crash in der regulären Firmware belassen. (Synthetischer Backtrace gegen das gebaute ELF erfolgreich; echter Geräte-Backtrace noch ungeprüft.)
- [x] 4.5 Build-Ergebnis, ausgeführte Prüfungen und verbleibende hardwareabhängige Einschränkungen in der README oder im Abschlussbericht festhalten.
