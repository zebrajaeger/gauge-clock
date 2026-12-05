## 1. Prozentkonfiguration und Umrechnung

- [x] 1.1 In `src/settings.h` neue `_FULL_SCALE_PERCENT`-Makros und `double`-Einstellungen mit Standard `3.94` einführen; Definitionen alter Tick-Makros mit hilfreicher Buildfehlermeldung ablehnen, auch bei gleichzeitig vorhandenen neuen Makros.
- [x] 1.2 Eine gemeinsame Timerauflösungsdefinition (produktiv 20 Bit) und eine reine, mit unterschiedlichen Auflösungen testbare Prozent-zu-Tick-Umrechnung mit Validierung vor Integer-Konvertierung und Abrunden implementieren.
- [x] 1.3 Die feste 80000-Tickgrenze durch die Prozentobergrenze `7.62939453125` und daraus abgeleitete auflösungsabhängige Tickgrenzen ersetzen; unterstützte Auflösung und Hardwaregrenzen absichern.

## 2. Ausgabepfad integrieren

- [x] 2.1 `gauge::Outputs::begin()` auf Prozentwerte umstellen, beide Werte vor Treiberstart validieren und einmalig in interne Tickwerte umrechnen; bei ungültigen Werten beide Ausgänge Low halten.
- [x] 2.2 `src/main.cpp` und alle Kalibrieraufrufstellen auf die neuen Prozent-Einstellungen umstellen, ohne Stunden-/Minutenabbildung oder bestehende Pin-Konfiguration zu verändern.
- [x] 2.3 `src/esp_pwm.cpp` an die gemeinsame Auflösungsdefinition und abgeleitete Tickobergrenze anbinden; 50 Hz, Initialisierung mit null und bestehende Fehlerabschaltung beibehalten.

## 3. Regressionstests und Buildprüfungen

- [x] 3.1 Hosttests für unabhängige Prozentwerte, `float`-/`double`-/Integer-Literale, Standardwert 3.94 %, Abrunden, Sub-Tick-Werte sowie identische Tastverhältnisse bei 16 und 20 Bit ergänzen.
- [x] 3.2 Null, exakte Obergrenze, negative Werte, Werte oberhalb der Grenze, NaN und beide Unendlichkeiten je Kalibrierkanal testen; ungültige Kalibrierung darf keinen Treiberstart auslösen.
- [x] 3.3 Bestehende Tests für monotone Zeigerabbildung, Begrenzung, nichtendliche normierte Werte, direkten Treiberschreibpfad, initiale Nullstellung und Fehlerabschaltung auf Prozentkalibrierung aktualisieren.
- [x] 3.4 Isolierte Konfigurations-/Buildtests für alte Makros, alte und neue Makros zusammen, Standardkonfiguration und neue Prozentmakros ergänzen; bestehende Pin-Konfigurationsfälle erhalten.
- [x] 3.5 `python tests/run_tests.py` und `python tests/check_builds.py` mit den vorhandenen Werkzeugoptionen ausführen und Ergebnisse einschließlich eventueller Umgebungsblocker dokumentieren; beide vorhandenen PlatformIO-Buildvarianten prüfen.

## 4. Dokumentation und Abschluss

- [x] 4.1 `config.example.h` auf explizit kommentierte Prozentwerte umstellen und README mit Einheit, Standardwert, Quantisierung und Migrationsformel `oldTicks * 100.0 / 1048576.0` ergänzen; private `config.h` nicht automatisch verändern.
- [x] 4.2 Bestehende Warnungen zu experimentellem Direktanschluss, Dauer-High, fehlendem unabhängigen Stromschutz und kontrollierter Messung erhalten; die Änderung 41306 → 41313 Ticks beim neuen Standard transparent beschreiben.
- [x] 4.3 Änderungen und Tests gegen das Spec-Delta prüfen; sicherstellen, dass der parallele Change `configure-gauge-output-pins` und fremde uncommittete Änderungen unverändert erhalten bleiben.

## Prüfergebnisse

- `python tests/run_tests.py`: erfolgreich; Prozent-/Quantisierungs-/Grenztests, exakte Rückumrechnung der Nutzerkalibrierung, vier Legacy-Makro-Ablehnungen sowie bestehende Pin-, PWM-, Zeit- und Portaltests bestanden. POSIX-Zeitzonenprüfung unter Windows separat über MSYS2 bestanden (nativer `tzset`-Unittest plattformbedingt übersprungen).
- `python tests/check_builds.py`: sechs isolierte Builds erfolgreich: ohne Konfiguration, mit bisherigen Pins, vertauschten Pins/offline, WLAN-idle, Rampenexperiment und NTP-Experiment. Zusätzliche Experiment-Aufrufstellen wurden mit migriert. Keine privaten Credentials gelesen/kopiert oder Hardware geflasht.
- `git diff --check`: erfolgreich. Bestehende Pin-Konfiguration und zugehörige Tests/Dokumentation bleiben erhalten; der parallele OpenSpec-Change wurde nicht verändert.
