## 1. Konfigurationsvertrag

- [x] 1.1 `GAUGE_HOURS_PIN` / `GAUGE_MINUTES_PIN` in `config.example.h` mit GPIO26/27 ergänzen, GPIO-Nummern erläutern und unabhängige Defaults sowie `settings`-Konstanten bereitstellen; lokale `config.h` unverändert lassen.
- [x] 1.2 Statische Validierung der im Design festgelegten Pinmenge und unterschiedlicher Kanalpins mit verständlichen Buildfehlern implementieren.

## 2. Treiber und Diagnose

- [x] 2.1 Feste Pinzuordnung aus `gauge_logic.h` entfernen; gemeinsame Treiberpinliste aus `settings` für LEDC-Initialisierung, frühes Low und Abschaltung verwenden.
- [x] 2.2 Diagnose und aktive Codepfade auf festes GPIO25/26 prüfen und auf konfigurierte Werte umstellen; LEDC-Kanalzuordnung, D2 und andere Experimente unverändert erhalten.

## 3. Host- und Buildtests

- [x] 3.1 PWM-Adaptertests mit isolierter nichtgeheimer Konfiguration für 26/27, 25/26 und vertauschte 27/26 ausführen; frühes Low, Kanalrouting, Teilinitialisierung, Schreibfehler und Abschaltung prüfen, unbeteiligte Pins unverändert lassen.
- [x] 3.2 Positive Konfigurationsproben ohne lokale Datei, mit fehlenden Pinmakros und mit jeweils nur einem gültigen Override ergänzen.
- [x] 3.3 Negative Kompilierproben für gleiche Pins einschließlich Default-Kollision, negative/zu große Werte sowie Flash-, Eingangs-, Boot-, UART- und D2-Pins ergänzen.
- [x] 3.4 Veralteten festen PWM-Grenztest 41307 durch `gauge::maxDuty + 1` ersetzen und sicherstellen, dass der Hostrunner jedes Testprogramm ausführt und dessen Exitcode prüft.
- [x] 3.5 Vollständige Hostregression sowie `esp32dev` und repräsentative Offline-/WLAN-Experimentbuilds mit kontrollierten nichtgeheimen Konfigurationen ausführen; aktuelle Kalibrierung, 80000-Tick-Grenze und Stundenabbildung unverändert nachweisen.

## 4. Anleitung und Übergabe

- [x] 4.1 README um Konfigurationsmakros, neue Standardverdrahtung 26/27, Beispiel für explizite alte 25/26-Belegung und Breaking-Hinweis für vorhandene Konfigurationen ohne Pinangaben ergänzen; historische Testberichte erhalten.
- [x] 4.2 Diff auf unbeabsichtigte Änderungen prüfen: keine lokalen Credentials, kein NVS-Reset, kein automatisches Umkonfigurieren von `config.h`, keine automatische Hardwarefahrt oder Upload.
- [x] 4.3 Vor einem späteren Hardwareupload reale Stunden-/Minutenverdrahtung mit Nutzer bestätigen; Hardwareprüfung als offen dokumentieren, solange sie nicht ausdrücklich durchgeführt wurde.

## Prüfergebnisse (05.12.2026)

- `python tests/run_tests.py`: vollständig erfolgreich; fünf isolierte Konfigurationsproben, drei PWM-Adaptervarianten, 56 erwartete negative Kompilierproben sowie Zeit-/Duty-/Netzwerk-/Portalregression und POSIX-Zeitzonenprüfung.
- `python tests/check_builds.py`: vier isolierte Builds erfolgreich: `esp32dev` ohne Konfiguration (26/27), `esp32dev` mit alten Pins 25/26, `experiment-offline` mit 27/26, `experiment-wifi-idle` mit 26/27. Nur erfundene Credentials, temporäre Images entfernt.
- `git diff --check`: erfolgreich. Kalibrierung, 80000-Tick-Obergrenze und Zeitabbildung unverändert; lokale Konfiguration nicht verändert und keine NVS-Operation ausgeführt.
- Kein Upload. Tatsächliche Verdrahtung und elektrische Hardwareprüfung offen; Bestätigung der Belegung vor einem späteren Upload erforderlich.
- Nutzer hat anschließend die tatsächliche Belegung bestätigt: Stundeninstrument GPIO26, Minuteninstrument GPIO27. Kein Upload im Rahmen dieser Bestätigung; elektrische Hardwareprüfung bleibt offen.
