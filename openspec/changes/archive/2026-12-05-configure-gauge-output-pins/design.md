## Context

`gauge_logic.h` enthält derzeit feste GPIO25/26-Konstanten, `esp_pwm.cpp` verwendet daraus eine Pinliste für Initialisierung und Abschaltung. `main.cpp` meldet die alte Belegung als festen Text. Konfiguration wird optional über `settings.h` aus `config.h` beziehungsweise `GAUGE_CONFIG_HEADER` geladen. Ein später `stop()`-Aufruf darf keine anderen Pins berühren als die konfigurierten Ausgänge. Die Tests des PWM-Adapters erwarten bislang explizit 25/26 und enthalten außerdem einen veralteten Grenztest mit 41307, obwohl die aktuelle Grenze bereits 80000 ist.

## Goals / Non-Goals

**Goals:** Stunden-/Minutenpin zur Buildzeit konfigurierbar machen; Defaults 26/27; frühes Low und Fehlerabschaltung auf denselben Pins; ungültige Zuordnungen vor Ausführung ablehnen; nachvollziehbare Migration.

**Non-Goals:** Laufzeit-Pinwechsel, NVS-Persistenz, Konfiguration über Captive Portal, andere ESP32-Familien, konfigurierbare D2-/UART-Pins, Änderung von Kalibrierung, PWM-Timing oder Zeitanzeige. Historische Berichte werden nicht rückwirkend umgeschrieben.

## Decisions

### Buildkonfiguration statt zusätzlicher Laufzeitparameter

`GAUGE_HOURS_PIN` (26) und `GAUGE_MINUTES_PIN` (27) werden in der Vorlage und als `#ifndef`-Defaults in `settings.h` definiert, mit `settings::hoursPin` / `settings::minutesPin` als zentralen Konstanten. Jede fehlende Definition fällt unabhängig auf ihren Default zurück. GPIO-Nummern sind gemeint, nicht physische Headerpositionen oder LEDC-Kanalnummern. Lokale `config.h` wird nicht automatisch ergänzt oder überschrieben.

Die festen Pinwerte werden aus der reinen Zeit-/Duty-Logik entfernt; der ESP32-Treiber bezieht seine Pinliste aus `settings`. Gegenüber einer Übergabe zur Laufzeit ist dies kleiner, passt zur bestehenden Konfiguration und erlaubt statische Prüfung. Beispieldefinitionen sind wie bisher die Konfigurationsvorlage; alternative Builds nutzen eine eigene Konfiguration über `GAUGE_CONFIG_HEADER`, keine widersprüchlichen Doppeldefinitionen.

### Explizite sichere Pinmenge für das unterstützte Board

Kompilierzeitvalidierung mit verständlichen `static_assert`-Meldungen: beide Pins verschieden und jeweils in `{4,13,14,16,17,18,19,21,22,23,25,26,27,32,33}`. Damit ausgeschlossen sind Flash-Pins 6..11, Eingänge 34..39, nicht verfügbare GPIOs, Boot-Strapping-Pins 0/2/5/12/15, UART0-Pins 1/3 und D2/GPIO2. Dieser konservative Satz ist auf den klassischen ESP32 im DOIT-DevKit-V1-Aufbau bezogen; er ist keine universelle Freigabe beliebiger ESP32-Module oder angeschlossener Peripherie.

Statt ungültige GPIOs zur Laufzeit zu testen oder auf alte Pins zurückzufallen, scheitert der Build. So kann selbst das frühe `pwm.stop()` vor `begin()` keinen ungültigen oder reservierten Pin umkonfigurieren. Für gültige Konfigurationen gilt der vorhandene Low-/Fehlerpfad weiterhin.

### Ein gemeinsamer Routingpfad

LEDC-Kanal 0 bleibt Stunden, Kanal 1 Minuten. `begin()`, `stop()`, teilweise Initialisierungsfehler und Diagnose verwenden stets die zentrale Pinliste; keine Rückfallzugriffe auf GPIO25/26. Frequenz, Auflösung, APB, Duty-Begrenzung und Fehlerlatch bleiben unverändert. Auch die Experimentumgebungen verwenden denselben Treiber und damit dieselbe Pinbelegung; ihre D2-Anzeige darf nicht kollidieren.

### Hosttests mit isolierter Konfiguration

PWM-Adaptertests mit einer expliziten nichtgeheimen Testkonfiguration kompilieren, damit die lokale `config.h` weder Einfluss hat noch notwendig ist. Mindestens Default 26/27, alternative 25/26 und vertauschte 27/26 testen: Kanalrouting, frühes Low vor `begin`, erfolgreiche Ausgabe, partielle Initialisierung, Updatefehler und Abschaltung. Für Alternativkonfigurationen prüfen, dass unbeteiligte alte GPIOs nicht zurückgesetzt werden.

Negative Kompilierproben prüfen identische Pins (einschließlich Kollision durch nur einen Override), negative/zu große Werte sowie Vertreter aller ausgeschlossenen Gruppen. Grenztests verwenden `gauge::maxDuty + 1` statt der veralteten festen 41307. Bestehende Testläufe müssen alle Testprogramme wirklich ausführen und deren Exitcodes prüfen; ein einzelnes PASS des Zeitlogiktests reicht nicht als vollständiger PWM-Nachweis.

## Risks / Trade-offs

- [Neue Defaults passen nicht zur alten Verdrahtung] → Breaking-Hinweis vor Upload: entweder GPIO26/27 verdrahten oder alte Werte ausdrücklich konfigurieren; keine automatische lokale Migration.
- [Einzelner Override kollidiert mit anderem Default] → Gemeinsame Prüfung verhindert identische Kanäle schon beim Build.
- [Konservative Pinmenge schließt technisch mögliche Pins aus] → Bewusster Schutz der Board-/UART-/Bootfunktionen; andere Belegungen benötigen explizite spätere Prüfung, kein Override der Validierung in diesem Change.
- [Falsche physische Verdrahtung] → GPIO-Nummern und Anschluss an GND dokumentieren; Tests beweisen Software-Routing, nicht die tatsächliche Verdrahtung oder Stromsicherheit.
- [Vorbestehende Spezifikation nennt 41306 als Obergrenze, Code bereits 80000] → Dieser Change lässt die Grenze unangetastet; bestehende Abweichung nicht still als GPIO-Änderung umdefinieren.

## Migration Plan

README und Vorlage zeigen 26/27 sowie explizite 25/26 für den alten Aufbau. Vorhandene `config.h` bleibt bytegleich. Ohne neue Definitionen gelten die neuen Defaults; vor Hardwareupload ist die gewünschte reale Belegung zu bestätigen. Zunächst Hosttests, negative Kompilierproben und Normal-/repräsentative Experimentbuilds mit nichtgeheimen Konfigurationen durchführen. Hardwaretest nach Bestätigung nur mit normaler Uhr, kein automatischer Vollausschlag/Sweep. Kein Upload allein durch diesen Vorschlag. Rollback mit alter Firmware erfordert wieder deren alte 25/26-Verdrahtung; NVS bleibt unverändert.
