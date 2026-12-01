## 1. Stundenabbildung und Regression

- [x] 1.1 `gauge::timeFractions` auf `h/24.0` für Stunden umstellen; Minutenformel und Eingabevalidierung unverändert lassen.
- [x] 1.2 Hosttests für alle 24 Stunden und alle Minuten-/Sekundenkombinationen ergänzen: identischer Stundenanteil pro Stunde, unverändert korrekter Minutenanteil.
- [x] 1.3 Grenzfälle 12:59:59→13:00:00 und 23:59:59→00:00:00 sowie ungültige Eingaben und direkte Vorwärts-/Rückwärtskorrekturen prüfen; Kalibrierung und Duty-Grenztests beibehalten.

## 2. Vollausschlagversion entfernen und Anleitung anpassen

- [x] 2.1 Ausschließlich Umgebung `manual-full-scale`, Makro-/Include-Zweig und `src/manual_full_scale.h` entfernen; übrige Experimente und lokale Dateien erhalten.
- [x] 2.2 README zur stündlich springenden Anzeige und unverändert sekündlich laufenden Minutenanzeige aktualisieren; Abgleichvariante als entfernt kennzeichnen, historische Berichte nicht umschreiben.
- [x] 2.3 Diff prüfen: keine Änderungen an `config.h`, gespeicherten Credentials, individuellen Endpunkten oder bestehender 80000-Tick-Obergrenze.

## 3. Prüfen und normale Uhr wiederherstellen

- [x] 3.1 Vollständige Hostregression ausführen und `esp32dev` erfolgreich bauen; keine Zugangsdaten protokollieren.
- [x] 3.2 Normale Uhr auf COM10 flashen und Uploadprüfung bestätigen; keine zeitlich begrenzte Abgleichversion mehr auf dem Gerät.
- [x] 3.3 Begrenzte serielle Prüfung auf gültige lokale Uhrzeit und bereite PWM durchführen, Port danach freigeben; Sollwerte aus gültiger Zeit prüfen, ohne Systemzeit zu manipulieren.
- [x] 3.4 Nutzer um visuelle Bestätigung von Stundenposition und laufender Minutenanzeige bitten; reale Stundenwechsel nur bei tatsächlicher Beobachtung als hardwaregeprüft dokumentieren, sonst ausdrücklich als offen festhalten.

## Prüfergebnisse (01.12.2026)

- Hostregression erfolgreich: alle 86400 Sekunden eines Tages prüfen den konstanten Stundenanteil und unveränderten Minutenverlauf; zusätzliche Grenzen, ungültige Eingaben und zustandslose Zeitkorrekturen.
- `esp32dev` erfolgreich gebaut und auf COM10 geflasht, Hashprüfung erfolgreich.
- Serielle Stichprobe 18:59:28 bis 18:59:31: `time: valid`, `PWM: ready`. Sollanteil Stunden 18/24 = 0,75; Minuten bei 18:59:28 = 3568/3600. Dies ist eine Prüfung anhand der gemeldeten Zeit, keine elektrische Duty-Messung.
- COM10 ohne absichtlichen Reset freigegeben. Keine NVS-Löschung oder Änderung der lokalen Kalibrierwerte.
- Visuelle Bestätigung der Stunden-/Minutenposition und des realen mechanischen Stundenwechsels bleibt offen; Nutzer wird im Abschluss darum gebeten. Keine künstliche Zeitkorrektur zur Hardwareprüfung vorgenommen.
