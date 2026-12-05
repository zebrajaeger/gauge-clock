## Context

`settings.h` stellt bisher vorzeichenbehaftete ganzzahlige Kalibrierwerte bereit. `gauge::Outputs::begin()` prüft sie und speichert Tickwerte; `duty()` skaliert normierte Zeigerpositionen. `EspPwm::begin()` konfiguriert separat einen 20-Bit-LEDC-Timer bei 50 Hz. Diese Trennung macht die Benutzerkalibrierung abhängig von der Timerauflösung.

Der aktuelle Arbeitsstand begrenzt Duty auf 80000 Ticks, während die archivierte Basisspezifikation noch 41306 nennt. Dieser Change übernimmt bewusst die aktuelle Codegrenze, ändert aber deren Einheit. Parallel vorhandene Pin-Konfigurationsänderungen dürfen nicht zurückgesetzt werden; der neue Spec-Delta ändert daher ausschließlich die Kalibrieranforderung und ergänzt neue Anforderungen, nicht die Pinbelegung.

## Goals / Non-Goals

**Goals:**
- Unabhängige Vollausschlagwerte für Stunden und Minuten in Prozent mit Nachkommastellen.
- Einheitliche Auflösungsdefinition für Umrechnung, Duty-Grenzen und LEDC-Konfiguration.
- Frühzeitige Validierung und unverändertes Fail-closed-Verhalten bei ungültiger Kalibrierung.
- Nachvollziehbare Migration ohne stillschweigende Änderung der Einheit alter Makros.

**Non-Goals:**
- Keine Änderung von PWM-Frequenz, produktiver 20-Bit-Auflösung, Pinbelegung, Zeitabbildung oder Netzwerkverhalten.
- Kein automatischer Timer-Fallback, keine Laufzeitkalibrieroberfläche und kein Hardware-Stromschutz.
- Keine Erweiterung des erlaubten elektrischen Betriebsbereichs.

## Decisions

### Explizite Prozent-Makros und interne double-Werte

Die neuen Makros heißen `GAUGE_HOURS_FULL_SCALE_PERCENT` und `GAUGE_MINUTES_FULL_SCALE_PERCENT`; Standard jeweils `3.94`. `settings` und die Kalibrier-API verarbeiten `double`, damit `3.94`, `3.94f` und ganzzahlige Literale möglich sind. Der Wert bezeichnet Prozent Duty, nicht Prozent einer weiteren Referenzkalibrierung. Die bisherigen Namen weiterzuverwenden wäre gefährlich: Ein alter Tickwert könnte eine unerwartet große Ansteuerung bedeuten. Wenn eines der alten Makros definiert ist, schlägt der Build mit einer Migrationsmeldung fehl, auch bei gleichzeitig vorhandenen neuen Makros.

### Gemeinsame Timerauflösung und explizite Quantisierung

Eine zentrale Konstante für die Auflösung in Bits wird sowohl von der reinen Umrechnungslogik als auch vom LEDC-Adapter verwendet; deren unterstützter Bereich wird geprüft. Der Produktivwert bleibt 20. Für einen validierten Prozentwert `p` und `N` Bits gilt:

`ticks = floor((p / 100.0) * (uint64_t{1} << N))`

LEDC beschreibt das Tastverhältnis durch Duty-Ticks pro `2^N` Periodenticks; deshalb wird nicht durch `2^N - 1` skaliert. Abrunden überschreitet den angeforderten Duty nicht. Grenzwerte werden vor jeder Konvertierung in einen Integer geprüft; die Registergrenze `2^N - 1` und die strengere Kalibriergrenze werden eingehalten. Die Prozent-zu-Tick-Umrechnung erfolgt einmal bei `Outputs::begin()`, nicht bei jedem Zeigerupdate. Die bestehende Zeigerabbildung einschließlich Abrunden bleibt unverändert. Eine testbare reine Umrechnung mit expliziter Auflösung erlaubt Tests für beispielsweise 16 und 20 Bit ohne Änderung der produktiven Hardwarekonfiguration.

### Physikalische Obergrenze als Prozentkonstante

Die bisherige Codegrenze von 80000 Ticks bei 20 Bit entspricht exakt `7.62939453125` %. Diese Konstante ersetzt die feste Tickobergrenze; daraus wird die jeweils gültige Tickgrenze über dieselbe Umrechnung abgeleitet. Sowohl Kalibrierung als auch direkter Treiberschreibpfad beachten die Grenze. Eine Beibehaltung von 80000 als auflösungsunabhängiger Tickgrenze würde das gewünschte Verhalten verfehlen; eine Freigabe bis 100 % würde den Betriebsbereich ungewollt erweitern.

Gültig sind ausschließlich endliche Werte im geschlossenen Intervall von null bis zu dieser Prozentgrenze. Negative Werte, NaN, Unendlich und größere Werte werden vor dem Start des Treibers abgelehnt; beide Ausgänge bleiben Low. Ein Instrument darf mit null deaktiviert werden, während das andere weiter nutzbar ist.

## Risks / Trade-offs

- [Standardwert ändert sich geringfügig] → `3.94` % ergibt bei 20 Bit 41313 statt 41306 Ticks. Dokumentation nennt die Quantisierung und erklärt die exakte Migration bestehender Kalibrierwerte; keine Behauptung identischer Defaults.
- [Verwechslung von Prozent und normiertem Anteil] → Suffix `_PERCENT`, Beispiel `3.94` und Erläuterung in Konfiguration und README.
- [Softwarebegrenzung wird als Stromschutz verstanden] → Vorhandene Warnungen zu Dauer-High, Messung und ungeschütztem Direktanschluss bleiben erhalten; die höhere Codegrenze wird nicht als sichere Instrumentenfreigabe beschrieben.
- [Spec-Drift und überlappender Pin-Change] → Abweichung zur Basisspezifikation offenlegen, nur Kalibrieranforderungen ersetzen und Pin-/Buildtest-Änderungen integrieren statt überschreiben.
- [Gleitkomma-Rundung] → Gemeinsame Konvertierungsfunktion, Prüfung vor Integer-Cast und Tests an Grenzwerten, mit `float`-Literalen und mehreren Auflösungen. Keine zusätzliche Behauptung höherer Präzision als die Timerquantisierung.

### Konkretisierte Beispielkalibrierung

Auf Nutzerwunsch enthält `config.example.h` die exakt umgerechneten aktuellen Werte: Stunden `3.96251678466796875` % (41550 Ticks), Minuten `4.11052703857421875` % (43102 Ticks bei 20 Bit). Dies ersetzt nur die Vorlagenwerte, nicht die interne Rückfallkonfiguration von jeweils `3.94` %. Regressionstests prüfen die exakte Tick-Rückumrechnung.

## Migration Plan

1. Neue Prozentkonfiguration, Validierung und gemeinsame Auflösungsdefinition mit Tests einführen.
2. Beispielkonfiguration und README aktualisieren. Alte private Tickwerte mit `percent = oldTicks * 100.0 / 1048576.0` umrechnen; beispielsweise entspricht 41306 exakt `3.93924713134765625` %. Private `config.h` nicht automatisch verändern oder Zugangsdaten lesen/ausgeben.
3. Beide alten Makros entfernen und die neuen Namen setzen; Buildfehler verhindern ein unbemerktes Zurückfallen auf Standardkalibrierung.
4. Hosttests und beide vorhandenen PlatformIO-Buildvarianten prüfen. Hardwaremessungen nur kontrolliert durch den Nutzer durchführen.

Rollback erfolgt durch Rücknahme der Implementierung und explizite Rückumstellung der privaten Konfiguration auf Tickwerte für die ursprüngliche Timerauflösung; kein automatischer Dual-Format-Modus.

## Open Questions

Keine blockierenden Fragen. Die tatsächliche elektrische Eignung einer Kalibrierung bleibt durch Hardwaremessung zu klären und liegt außerhalb dieses Changes.
