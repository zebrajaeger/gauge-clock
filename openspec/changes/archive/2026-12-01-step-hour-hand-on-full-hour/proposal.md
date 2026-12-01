## Why

Die Stundenanzeige soll eindeutig die aktuelle volle Stunde anzeigen, statt zwischen Stundenmarkierungen fortzulaufen. Der manuelle Vollausschlagabgleich ist abgeschlossen; danach soll wieder die normale WLAN-/NTP-Uhr laufen.

## What Changes

- Stundenanteil wird aus der aktuellen lokalen Stunde als `h / 24.0` berechnet: beispielsweise 12:00:00 bis 12:59:59 unverändert auf 12, ab 13:00:00 auf 13.
- Minutenanzeige bleibt sekündlich fortlaufend mit `(m*60+s)/3600`.
- Stundenwechsel werden spätestens beim nächsten regulären sekündlichen Anzeigeupdate ohne zusätzliche Animation übernommen. NTP-Korrekturen und Sommerzeitwechsel verwenden sofort die dann gültige Stunde.
- Separate Umgebung `manual-full-scale`, zugehöriger Include-Zweig und `src/manual_full_scale.h` werden gezielt entfernt; andere Experimente bleiben erhalten.
- Nach Implementierung und Prüfungen normale `esp32dev`-Uhr auf COM10 wiederherstellen, ohne Fünf-Minuten-Abschaltung.
- Bestehende individuelle Kalibrierwerte und die bereits festgelegte Obergrenze von 80000 Ticks bleiben unverändert. Kein neuer Kalibriermodus.

## Capabilities

### New Capabilities

Keine.

### Modified Capabilities

- `network-gauge-clock`: Stundenweise statt kontinuierlicher Stundenabbildung bei unverändert fortlaufender Minutenanzeige, einschließlich Zeitkorrekturen und Tageswechsel.

## Impact

Betroffen: `src/gauge_logic.h`, zugehörige Hosttests, README sowie gezielte Entfernung der Vollausschlag-Testumgebung in `platformio.ini`, `src/main.cpp` und `src/manual_full_scale.h`. Keine neuen Abhängigkeiten, NVS-Formate oder Bedienoberflächen. `config.h`, Zugangsdaten, Kalibrierung, WLAN-/NTP-/Portalabläufe und andere lokale Dateien werden nicht verändert. Historische Testberichte bleiben als solche erhalten. Die reale mechanische Bewegung dauert physikalisch eine gewisse Zeit; „Sprung“ bezeichnet die unmittelbare Sollwertänderung, nicht eine garantierte Einschwingzeit.
