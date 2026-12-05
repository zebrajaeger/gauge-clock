# PWM Gauge Output

## Purpose

Zwei hochauflösende, begrenzte Instrumentausgänge mit dokumentierten Grenzen des experimentellen Direktanschlusses bereitstellen.
## Requirements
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

### Requirement: Einheitlich begrenzte Instrumentausgabe

Alle Duty-Schreibstellen SHALL auf den pro Instrument konfigurierten Vollausschlagwert und eine absolute softwareseitige Kalibrierobergrenze von `7.62939453125` % Duty begrenzt sein. Diese Obergrenze entspricht der bisherigen Codegrenze von 80000 Ticks bei 20 Bit und SHALL bei anderer Auflösung dasselbe Tastverhältnis begrenzen. Kalibrierwerte SHALL endliche Prozentwerte im geschlossenen Bereich von null bis zu dieser Obergrenze sein; ungültige Einstellungen SHALL beide Ausgänge deaktivieren und Low halten. Nichtendliche normierte Eingangswerte SHALL Duty null ergeben; endliche normierte Werte SHALL auf [0,1] begrenzt und monoton auf den konfigurierten ganzzahligen Duty-Bereich abgebildet werden. Diese Softwaregrenze SHALL nicht als unabhängiger elektrischer Stromschutz dargestellt werden.

#### Scenario: Grenzen und Kalibrierung
- **WHEN** ein Instrument auf `3.125` % kalibriert ist, der Timer 20 Bit verwendet und die normierten Werte 0, 0,5, 1 und 2 erhält
- **THEN** ergeben sich Duty-Werte 0, 16384, 32768 und 32768

#### Scenario: Ungültige Eingabe oder Konfiguration
- **WHEN** ein normierter Eingang NaN oder unendlich ist
- **THEN** ergibt sich für den betroffenen Ausgang Duty null

#### Scenario: Ungültige Prozentkalibrierung
- **WHEN** mindestens ein Kalibrierwert negativ, NaN, unendlich oder größer als `7.62939453125` ist
- **THEN** werden beide Ausgänge Low gehalten und kein PWM-Ausgabebetrieb gestartet

#### Scenario: Inklusive Kalibriergrenzen
- **WHEN** bei 20 Bit ein Instrument auf null und das andere auf `7.62939453125` % konfiguriert wird
- **THEN** ist die Konfiguration gültig, das erste Instrument bleibt bei null und das zweite erreicht höchstens 80000 Ticks

#### Scenario: Direkter Treiberschreibpfad
- **WHEN** ein direkter PWM-Schreibaufruf einen Tickwert oberhalb der aus der Prozentobergrenze abgeleiteten Grenze übergibt
- **THEN** lehnt der Treiber den Schreibaufruf ab

### Requirement: Nullstellung und dokumentierte elektrische Grenzen

Die Firmware SHALL die Ausgänge frühestmöglich Low initialisieren, vor erster gültiger Uhrzeit bei null halten und SHALL keinen automatischen Sweep ausführen. Die Dokumentation SHALL den Direktanschluss als ungeschützten experimentellen Aufbau ausweisen, nominales Duty-Modell und Dauer-High-Risiko erläutern und SHALL keine Stromschutzgarantie aus der Softwarebegrenzung ableiten.

#### Scenario: Boot ohne gültige Zeit
- **WHEN** die Firmware startet und noch keine initiale NTP-Synchronisation vorliegt
- **THEN** bleiben beide Duty-Werte null und es erfolgt keine Kalibrierfahrt

#### Scenario: Hardwareinbetriebnahme vorbereiten
- **WHEN** ein Nutzer die Anleitung für Instrumente mit 100 µA und 1300 Ω liest
- **THEN** findet er die nominellen 3,94 % Duty, ungefähr 2,54 mA bei dauerhaft High, fehlenden unabhängigen Schutz und die Forderung nach kontrollierter Vorabmessung einschließlich Puls-/Transientenbewertung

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

### Requirement: Prozentbasierte Vollausschlagkonfiguration

Die Firmware SHALL unabhängige Kalibrierungen über `GAUGE_HOURS_FULL_SCALE_PERCENT` und `GAUGE_MINUTES_FULL_SCALE_PERCENT` anbieten und diese als `double` verarbeiten. Ganzzahlige sowie `float`- und `double`-Literale SHALL akzeptiert werden, sofern sie im erlaubten Bereich liegen. Der Wert SHALL Prozent des PWM-Tastverhältnisses bezeichnen; `3.94` bedeutet 3,94 % und nicht einen normierten Anteil. Ohne explizite Einstellungen SHALL für beide Instrumente `3.94` gelten. Die Dokumentation SHALL die Einheit, die Migration alter Tickwerte und die weiterhin bestehenden elektrischen Einschränkungen erklären.

#### Scenario: Unabhängige Nachkommastellen
- **WHEN** Stunden mit `3.125f` und Minuten mit `1.5625` bei 20 Bit konfiguriert werden
- **THEN** betragen die maximalen Duty-Werte 32768 beziehungsweise 16384 Ticks

#### Scenario: Standardkonfiguration
- **WHEN** weder alte noch neue Kalibriermakros definiert sind
- **THEN** verwenden beide Instrumente `3.94` % und bei 20 Bit jeweils 41313 Ticks Vollausschlag

#### Scenario: Alte Makros verhindern stillschweigende Migration
- **WHEN** `GAUGE_HOURS_FULL_SCALE` oder `GAUGE_MINUTES_FULL_SCALE` weiterhin definiert ist, auch zusätzlich zu neuen Prozentmakros
- **THEN** schlägt der Build mit einer verständlichen Migrationsmeldung fehl, statt den Tickwert als Prozent zu behandeln oder stillschweigend einen Standard zu verwenden

### Requirement: Auflösungsunabhängige Umrechnung

Die Firmware SHALL die Timerauflösung aus einer gemeinsamen Definition sowohl für die LEDC-Konfiguration als auch für die Duty-Umrechnung beziehen. Ein validierter Prozentwert `p` SHALL bei `N` Auflösungsbits als `floor((p / 100.0) * 2^N)` in Duty-Ticks umgerechnet werden. Alle Integer-Konvertierungen SHALL erst nach erfolgreicher Validierung erfolgen; resultierende Werte SHALL innerhalb der Hardware- und Kalibriergrenzen liegen. Der produktive Timer SHALL weiterhin 20 Bit bei 50 Hz ohne automatischen Fallback verwenden.

#### Scenario: Gleiche Kalibrierung bei anderer Auflösung
- **WHEN** die reine Umrechnungsfunktion `3.125` % mit 16 Bit beziehungsweise 20 Bit umrechnet
- **THEN** entstehen 2048 beziehungsweise 32768 Ticks und damit dasselbe Tastverhältnis

#### Scenario: Abrunden auf ganze Ticks
- **WHEN** `3.94` % bei 20 Bit in Duty-Ticks umgerechnet wird
- **THEN** ist das Ergebnis 41313 und überschreitet das angeforderte Tastverhältnis nicht

#### Scenario: Quantisierung unterhalb eines Ticks
- **WHEN** ein gültiger positiver Prozentwert kleiner als ein Timer-Tick ist
- **THEN** wird der Vollausschlag auf null Ticks abgerundet, ohne Überlauf oder Aufrunden
