## Context

`gauge::timeFractions` berechnet bisher den Stundenanteil einschließlich Minuten und Sekunden. Die normale Hauptschleife übergibt die Zeit einmal pro Sekunde an die begrenzten Ausgänge. Auf dem Gerät läuft derzeit die separate Vollausschlagversion zum manuellen Abgleich. Der Nutzer hat den Endpunkt mit Stundenwert 43480 und Minutenwert 43102 als passend beurteilt; die bestehende, ausdrücklich gewählte Kalibrierobergrenze ist 80000 Ticks. Lokale Konfiguration bleibt privat und unverändert. Zwischen der älteren PWM-Spezifikation (41306 als Obergrenze) und dem bereits geänderten Arbeitsstand besteht eine vorbestehende Abweichung; dieser Change verändert die Grenze nicht erneut.

## Goals / Non-Goals

**Goals:** Stundenzeiger hält die volle lokale Stunde und wechselt erst beim Stundenwechsel; Minutenzeiger bleibt unverändert. Abgleichversion gezielt entfernen und die normale Uhr wiederherstellen.

**Non-Goals:** Umschaltbarer kontinuierlicher Modus, animierte Sprünge, neue Kalibrierung, Touchbedienung, Änderung elektrischer Grenzen, Entfernung früherer Experimente, Korrektur historischer Testberichte oder vollständige Aufarbeitung der vorbestehenden PWM-Spezifikationsabweichung.

## Decisions

### Abbildung direkt aus der lokalen Stunde

Nach unveränderter Eingabevalidierung liefert `timeFractions(h,m,s)` `{h / 24.0, (m*60+s)/3600.0}`. Fließkommadivision verhindert ganzzahlige Abrundung auf null. Die Stunde ist 0..23: 23:59 bleibt auf 23, Mitternacht steht auf 0, nicht auf 24. Die 24-Markierung bleibt der kalibrierte Skalenendpunkt, keine reguläre Tagesstunde.

Kein zusätzlicher Stunden-Timer und kein Cache: Bei Neustart, verspätetem Loop, NTP-Sprung oder Sommerzeitwechsel wird stets direkt die richtige lokale Stunde übernommen, ohne übersprungene Stunden nachzuholen. Eine separate stündliche Task wäre komplexer und könnte nach Zeitkorrekturen veraltete Werte halten.

### Sekündlichen Ausgabetakt beibehalten

Beide Kanäle können weiterhin im normalen sekündlichen Takt geschrieben werden; der Stunden-Duty bleibt innerhalb einer lokalen Stunde exakt identisch. Nur sein Sollwert springt. Kein exklusiver Interrupt zur exakten Sekundengrenze; sichtbare Aktualisierung spätestens beim nächsten regulären Displaytick. Die mechanische Einschwingzeit wird nicht festgelegt. Netzwerk, NTP, Holdover und Portal bleiben unverändert.

### Nur Vollausschlagvariante zurücknehmen

Gezielt `manual-full-scale` aus `platformio.ini`, den `GAUGE_MANUAL_FULL_SCALE`-Zweig aus `src/main.cpp` und `src/manual_full_scale.h` entfernen. Nicht per pauschalem Git-Restore arbeiten, da dieselben Dateien ältere uncommittete Experimentänderungen enthalten. `esp32dev` bleibt Standard. Kalibrierwerte weder zurücksetzen noch ausgeben, außer den nichtgeheimen Werten bei Bedarf zur Diagnose; kein NVS-Löschen.

### Anforderungen und Regression

Die bestehende Abbildungsanforderung erhält unter gleichem Requirement-Namen den vollständigen neuen Inhalt; der historische Titel bleibt für Delta-Kompatibilität erhalten, die Beschreibung macht die neue diskrete Stundenabbildung eindeutig. Tests prüfen alle 24 Stunden mit allen Minuten/Sekunden, Minutenverlauf, ungültige Eingaben, Stunden-/Tagesgrenzen und simulierte Zeitkorrekturen. README-Beispiele auf 12:30 → Stunden 12/24 und Minuten 1/2 ändern.

## Risks / Trade-offs

- [Stundenanzeige wirkt bis 59:59 unverändert] → Genau gewollt; Beispiele und Verhalten ausdrücklich dokumentieren.
- [Sommerzeit/NTP kann Stunde rückwärts oder um mehrere Stunden springen lassen] → Aktuelle lokale Stunde direkt übernehmen, keine künstliche Sequenz oder Verzögerung.
- [Entfernen eines Include-Zweigs beschädigt andere Experimente] → Diff gezielt prüfen und Normalbuild testen; keine breiten Reverts.
- [Ungeschützter Direktanschluss] → Vorbestehende elektrische Warnungen behalten; Endpunktpassung ist kein Stromschutz-Nachweis.

## Migration Plan

Hosttests aktualisieren und ausführen, Normalbuild erstellen, gezielte Änderungen prüfen. Danach `esp32dev` auf COM10 flashen und begrenzt seriell gültige Zeit sowie berechnete Sollwerte prüfen, ohne Credentials zu protokollieren. Nutzer bestätigt die visuelle Stunden-/Minutenanzeige; reale Bewegung zur vollen Stunde nur als geprüft dokumentieren, wenn beobachtet. Keine Systemzeit manipulieren und keine zusätzliche Sweeper-Firmware einsetzen. Kein Commit oder Archivieren ohne separaten Auftrag. Rollback der Stundenabbildung kann gezielt erfolgen, ohne Kalibrierung oder Credentials anzutasten.
