## MODIFIED Requirements

### Requirement: Explizite hochauflösende PWM
Die Firmware SHALL zwei nichtinvertierte LEDC-Kanäle an den zur Buildzeit konfigurierten GPIOs für Stunden und Minuten mit gemeinsamem Timer, 20 Bit, 50 Hz und expliziter APB-Taktquelle konfigurieren. LEDC-Kanal 0 SHALL das Stundeninstrument und Kanal 1 das Minuteninstrument bedienen. Die Defaults SHALL GPIO26 für Stunden und GPIO27 für Minuten sein. Sie SHALL die erfolgreiche Initialisierung prüfen und SHALL Auflösung oder Frequenz nicht stillschweigend ändern. Frühe Nullstellung und sämtliche Fehler-/Abschaltpfade SHALL dieselben konfigurierten GPIOs verwenden und SHALL keine nicht konfigurierten alten Ausgangspins umkonfigurieren.

#### Scenario: Erfolgreiche Initialisierung
- **WHEN** der klassische ESP32 die Konfiguration unterstützt und beide Kanäle initialisiert werden
- **THEN** verwenden beide Ausgänge 20 Bit bei nominal 50 Hz und starten mit Duty null auf den konfigurierten Pins

#### Scenario: Timer oder Kanal schlägt fehl
- **WHEN** eine benötigte LEDC-Initialisierung oder ein Hardware-Duty-Update fehlschlägt
- **THEN** werden beide konfigurierten Ausgänge softwareseitig deaktiviert und Low gesetzt und ein Fehler ohne automatischen PWM-Fallback gemeldet

#### Scenario: Abschaltung vor Initialisierung
- **WHEN** bei gültiger Konfiguration `stop()` vor der ersten Timer-/Kanalinitialisierung aufgerufen wird
- **THEN** werden ausschließlich die beiden konfigurierten Ausgangspins Low initialisiert und keine alten Pinzuordnungen zusätzlich verändert

## ADDED Requirements

### Requirement: Konfiguration und Validierung der Ausgangspins
`config.example.h` SHALL `GAUGE_HOURS_PIN` und `GAUGE_MINUTES_PIN` mit den GPIO-Nummern 26 und 27 dokumentieren. `settings.h` SHALL jede fehlende Definition unabhängig auf denselben Default setzen und explizite Definitionen aus der ausgewählten Konfiguration übernehmen. Beide Pins SHALL verschieden sein und für das unterstützte DOIT ESP32 DevKit V1 jeweils aus `{4,13,14,16,17,18,19,21,22,23,25,26,27,32,33}` stammen; andernfalls SHALL der Build mit verständlicher Diagnose fehlschlagen, ohne stillen Fallback. Bestehende lokale Konfigurationen SHALL nicht automatisch überschrieben oder ergänzt werden. Laufzeitdiagnose und aktuelle Verdrahtungsanleitung SHALL die neue beziehungsweise tatsächliche konfigurierte Belegung statt festem GPIO25/26 nennen.

#### Scenario: Keine Pinangaben vorhanden
- **WHEN** ohne lokale Konfiguration oder mit einer Konfiguration ohne Pinmakros gebaut wird
- **THEN** verwendet Stunden GPIO26 und Minuten GPIO27

#### Scenario: Alte Verdrahtung ausdrücklich übernehmen
- **WHEN** `GAUGE_HOURS_PIN` als 25 und `GAUGE_MINUTES_PIN` als 26 definiert sind
- **THEN** werden Stunden auf GPIO25 und Minuten auf GPIO26 initialisiert, ausgegeben und abgeschaltet

#### Scenario: Einzelner gültiger Override
- **WHEN** nur `GAUGE_HOURS_PIN` als 25 definiert ist
- **THEN** verwendet Stunden GPIO25 und Minuten den Default GPIO27

#### Scenario: Gleiche Pins
- **WHEN** beide effektiven Pins gleich sind, auch durch einen einzelnen Override auf den Default des anderen Kanals
- **THEN** scheitert der Build mit einer Diagnose zur Pinüberschneidung

#### Scenario: Reservierter oder ungültiger Pin
- **WHEN** ein Pin negativ, nicht vorhanden, nur eingabefähig oder außerhalb der zugelassenen Pinmenge ist
- **THEN** scheitert der Build vor Hardwareausführung mit einer Diagnose zum ungeeigneten Ausgangspin
