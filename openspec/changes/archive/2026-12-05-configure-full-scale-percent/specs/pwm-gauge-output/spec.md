## MODIFIED Requirements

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

## ADDED Requirements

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
