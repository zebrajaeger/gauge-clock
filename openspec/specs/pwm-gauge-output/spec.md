# PWM Gauge Output

## Purpose

Zwei hochauflösende, begrenzte Instrumentausgänge mit dokumentierten Grenzen des experimentellen Direktanschlusses bereitstellen.

## Requirements

### Requirement: Explizite hochauflösende PWM

Die Firmware SHALL zwei nichtinvertierte LEDC-Kanäle an GPIO25 für Stunden und GPIO26 für Minuten mit gemeinsamem Timer, 20 Bit, 50 Hz und expliziter APB-Taktquelle konfigurieren. Sie SHALL die erfolgreiche Initialisierung prüfen und SHALL Auflösung oder Frequenz nicht stillschweigend ändern.

#### Scenario: Erfolgreiche Initialisierung
- **WHEN** der klassische ESP32 die Konfiguration unterstützt und beide Kanäle initialisiert werden
- **THEN** verwenden beide Ausgänge 20 Bit bei nominal 50 Hz und starten mit Duty null

#### Scenario: Timer oder Kanal schlägt fehl
- **WHEN** eine benötigte LEDC-Initialisierung oder ein Hardware-Duty-Update fehlschlägt
- **THEN** werden beide Ausgänge softwareseitig deaktiviert und Low gesetzt und ein Fehler ohne automatischen PWM-Fallback gemeldet

### Requirement: Einheitlich begrenzte Instrumentausgabe

Alle Duty-Schreibstellen SHALL auf den pro Instrument konfigurierten Vollausschlagwert und die absolute Obergrenze 41306 Ticks bei 20 Bit begrenzt sein. Kalibrierwerte SHALL im Bereich 0 bis 41306 liegen; ungültige Einstellungen SHALL beide Ausgänge deaktivieren. Nichtendliche Eingangswerte SHALL Duty null ergeben; endliche Werte SHALL auf [0,1] begrenzt und monoton auf den konfigurierten Duty-Bereich abgebildet werden.

#### Scenario: Grenzen und Kalibrierung
- **WHEN** ein Instrument einen Vollausschlagwert von 40000 hat und die normierten Werte 0, 0,5, 1 und 2 erhält
- **THEN** ergeben sich Duty-Werte 0, 20000, 40000 und 40000

#### Scenario: Ungültige Eingabe oder Konfiguration
- **WHEN** ein Eingang NaN ist oder ein Vollausschlagwert oberhalb 41306 eingestellt wird
- **THEN** führt NaN für den betroffenen Ausgang zu null und die ungültige Konfiguration deaktiviert beide Ausgänge

### Requirement: Nullstellung und dokumentierte elektrische Grenzen

Die Firmware SHALL die Ausgänge frühestmöglich Low initialisieren, vor erster gültiger Uhrzeit bei null halten und SHALL keinen automatischen Sweep ausführen. Die Dokumentation SHALL den Direktanschluss als ungeschützten experimentellen Aufbau ausweisen, nominales Duty-Modell und Dauer-High-Risiko erläutern und SHALL keine Stromschutzgarantie aus der Softwarebegrenzung ableiten.

#### Scenario: Boot ohne gültige Zeit
- **WHEN** die Firmware startet und noch keine initiale NTP-Synchronisation vorliegt
- **THEN** bleiben beide Duty-Werte null und es erfolgt keine Kalibrierfahrt

#### Scenario: Hardwareinbetriebnahme vorbereiten
- **WHEN** ein Nutzer die Anleitung für Instrumente mit 100 µA und 1300 Ω liest
- **THEN** findet er die nominellen 3,94 % Duty, ungefähr 2,54 mA bei dauerhaft High, fehlenden unabhängigen Schutz und die Forderung nach kontrollierter Vorabmessung einschließlich Puls-/Transientenbewertung
