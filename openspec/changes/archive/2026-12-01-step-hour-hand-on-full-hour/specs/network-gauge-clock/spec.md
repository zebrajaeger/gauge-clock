## MODIFIED Requirements

### Requirement: Kontinuierliche 24-Stunden- und Minutenabbildung
Mindestens einmal pro Sekunde SHALL gültige lokale Zeit als diskreter Stundenanteil `h/24.0` und kontinuierlicher Minutenanteil `(m*60+s)/3600.0` an die begrenzte PWM-Abbildung übergeben werden. Minuten und Sekunden SHALL den Stundenanteil nicht beeinflussen. Die Skalen SHALL 0–24 Stunden und 0–60 Minuten darstellen; die reguläre Stundenanzeige SHALL die lokale Stunde 0..23 darstellen und innerhalb derselben lokalen Stunde unverändert bleiben. Tages-/Stundenwechsel und NTP-/Sommerzeitsprünge SHALL beim nächsten regulären sekündlichen Anzeigeupdate direkt übernommen werden, ohne zusätzliche Animation oder Nachholen übersprungener Stunden. Ungültige Zeiteingaben SHALL beide Anteile null ergeben. Bestehende Regeln zur Zeitgültigkeit, Ausgabe vor erster Synchronisation, Holdover, Kalibrierung und PWM-Begrenzung SHALL unverändert gelten.

#### Scenario: Mittag und halbe Minuteinskala
- **WHEN** die lokale Zeit 12:30:00 ist
- **THEN** beträgt der Stundenanteil 12/24 und der Minutenanteil 0,5

#### Scenario: Unveränderte Stundenposition innerhalb einer Stunde
- **WHEN** die lokale Zeit von 12:00:00 bis 12:59:59 fortschreitet
- **THEN** bleibt der Stundenanteil stets 12/24, während sich der Minutenanteil sekündlich entsprechend der Zeit verändert

#### Scenario: Sprung zur nächsten Stunde
- **WHEN** die lokale Zeit von 12:59:59 auf 13:00:00 wechselt
- **THEN** wechselt der Stundenanteil beim nächsten Anzeigeupdate von 12/24 auf 13/24 und der Minutenanteil auf null

#### Scenario: Tageswechsel
- **WHEN** die lokale Zeit von 23:59:59 auf 00:00:00 wechselt
- **THEN** springen beide Instrumentanteile auf null, ohne jemals einen Wert oberhalb des jeweiligen Vollausschlags anzufordern

#### Scenario: NTP oder Sommerzeit korrigiert die Stunde
- **WHEN** sich die gültige lokale Uhrzeit durch NTP oder Zeitzonenumrechnung beispielsweise von 02:45:00 auf 02:10:00 oder von 02:59:59 auf 03:00:00 ändert
- **THEN** wird direkt der Anteil der resultierenden lokalen Stunde ausgegeben, im ersten Fall unverändert 2/24 und im zweiten Fall 3/24, und die Minutenanzeige folgt der korrigierten Zeit

#### Scenario: Ungültige Zeiteingabe
- **WHEN** Stunde, Minute oder Sekunde außerhalb ihres gültigen Bereichs liegt
- **THEN** liefert die Zeitabbildung für beide Kanäle null
