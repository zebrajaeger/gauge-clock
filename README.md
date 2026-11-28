# Gauge Clock – ESP32-Grundgerüst

PlatformIO-/Arduino-Projekt für das **DOIT ESP32 DevKit V1**. Die Firmware meldet
den Start in Grün und gibt jede Sekunde ein Lebenszeichen mit der Laufzeit aus.
Uhr-, Display- oder Netzwerkfunktionen sind noch nicht enthalten.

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

## Prüfung und verbleibende Hardwaretests

Prüfstand: 28.11.2026, Windows, PlatformIO Core 6.2.0.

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
