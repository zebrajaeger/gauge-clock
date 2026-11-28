## 1. Lokale Konfiguration

- [x] 1.1 `config.example.h` im Projektstamm mit leeren WLAN-Werten, NTP-Server, POSIX-Zeitzone und getrennten Vollausschlag-Dutys bis maximal 41306 anlegen.
- [x] 1.2 `/config.h` in `.gitignore` aufnehmen und optionalen Header-Include samt Root-Include-Pfad und konfigurationslosem Fallback einrichten; keine bestehende lokale Datei lesen/protokollieren oder überschreiben.
- [x] 1.3 Konfiguration validieren und fehlende SSID sowie ungültige Kalibrierung mit deaktiviertem Netz beziehungsweise deaktivierten Instrumenten und geheimnisfreier Diagnose behandeln.

## 2. PWM und Abbildungslogik

- [x] 2.1 Reine Funktionen für Stunden-/Minutenanteil und normierten Duty implementieren; Nichtendliches auf null, endliche Werte begrenzen und Kalibriergrenzen zentral erzwingen.
- [x] 2.2 IDF-LEDC-API gegen installierte Header prüfen und zwei Kanäle an GPIO25/26 mit gemeinsamem High-Speed-Timer, APB-Takt, 20 Bit und 50 Hz bei initialem Duty null konfigurieren.
- [x] 2.3 Frühzeitiges GPIO-Low, Prüfung der Timer-/Kanal-/Update-Rückgaben und Fehlerabschaltung beider Ausgänge einschließlich Teilinitialisierungsabbau umsetzen; keinen Sweep oder stillen Fallback einbauen.

## 3. WLAN und Uhrzeit

- [x] 3.1 Zeitgesteuerten WLAN-Verbindungsablauf mit 15-s-Versuchsfenster, 30-s-Retry-Abstand und nichtblockierender Statusdiagnose ohne Credential-Ausgabe implementieren.
- [x] 3.2 SNTP mit konfigurierbarem Server und POSIX-Zeitzone initialisieren, bestätigte erste Synchronisation erfassen und 30-s-Wartestatus ohne Freigabe der Instrumente vor Synchronisation implementieren.
- [x] 3.3 Zustände und sekündliche Anzeige integrieren: Null vor gültiger Zeit, lokale 24h-/Minutenabbildung, Holdover bei Netzausfall, Wiederverbindung und unmittelbare Übernahme von Zeitkorrekturen; bestehende serielle Diagnose erhalten.

## 4. Automatisierte Prüfung

- [x] 4.1 Hosttests für Mitternacht, Mittag, 12:30, 23:59:59, Stundenwechsel und monotone Duty-Abbildung mit Grenzwerten, NaN/Inf und ungültiger Kalibrierung ergänzen und ausführen.
- [x] 4.2 Mit Test-Doubles fehlende Konfiguration, WLAN-/NTP-Ausfall, initiale Synchronisation, Holdover, Retry-Zeiten und LEDC-Fehlerabschaltung prüfen; Winter-/Sommerzeitumrechnung abdecken.
- [x] 4.3 ESP32-Build ohne lokale `config.h` und mit separater temporärer Testkonfiguration mit erfundenen Credentials prüfen, ohne vorhandene lokale Konfiguration zu überschreiben oder Artefakte mit echten Credentials weiterzugeben.
- [x] 4.4 Mit `git check-ignore` Ausschluss der Root-`config.h` und Versionierbarkeit von `config.example.h` nachweisen; Quellcode/Tests auf Credential-Logging prüfen und Erhalt von COM10, Uploadrate und Monitorfiltern bestätigen.

## 5. Dokumentation und kontrollierte Abnahme

- [x] 5.1 README um Kopieren der Konfiguration, erneuten Build, Firmware-Geheimnisse, NTP/Zeitzone, Skalenabbildung, Kalibrierung, Pinbelegung und Netzwerkfehlerzustände ergänzen.
- [x] 5.2 Direktanschlussrisiken, nominales 3,94-%-Modell, 41306-Tick-Grenze, nur etwa 15,3 Bit nutzbaren Stellbereich und fehlenden unabhängigen Überlastungsschutz dokumentieren; keine elektrische Freigabe behaupten.
- [x] 5.3 Hardware-Prüfplan für unbelastete GPIOs/Ersatzlast, 50 Hz, Duty-Grenzen, Reset/Fehlerfälle und erst danach vorsichtige Instrumentmessung einschließlich Pulsstrom, Transienten und Zeigerruhe erstellen. Ohne ausdrückliche Freigabe keinen Upload/Sweep ausführen; nicht ausgeführte Messungen klar als offen kennzeichnen.
- [x] 5.4 Ergebnisse und verbleibende Hardwareeinschränkungen festhalten und `openspec validate add-pwm-gauge-clock --strict` ausführen.
