## ADDED Requirements

### Requirement: Vorrang flüchtiger Instrumentübersteuerungen

Die Normalfirmware SHALL vor der PWM-Ausgabe für jeden Kanal einen aktiven seriellen Override gegenüber der automatischen Zeitabbildung priorisieren. Manuelle Stundenwerte 0–24 SHALL als `hours/24.0` und manuelle Minutenwerte 0–60 als `minutes/60.0` ausgegeben werden, ohne Sekundenfortschritt oder Abhängigkeit von gültiger NTP-Zeit. Bestehende Regeln zur Nullstellung ohne gültige Zeit, zur automatischen Stunden-/Minutenabbildung und zu Holdover SHALL weiterhin für nicht übersteuerte Kanäle gelten. Änderungen SHALL spätestens beim nächsten sekündlichen Anzeigeupdate übernommen werden. NTP und Systemzeit SHALL im Hintergrund unverändert weiterlaufen. Nach gemeinsamem Widerruf oder Reset SHALL die aktuelle automatische Zeit beziehungsweise null ohne gültige Zeit für beide Kanäle gelten. Kalibrierung, PWM-Begrenzung und Fehlerabschaltung SHALL auch bei Override unverändert gelten.

#### Scenario: Abgleich ohne Netz
- **WHEN** noch keine NTP-Synchronisation stattgefunden hat und nur Stunde 24 manuell übersteuert wird
- **THEN** zeigt der Stundenkanal seinen kalibrierten Vollausschlag und der nicht übersteuerte Minutenkanal null

#### Scenario: Synchronisation während Übersteuerung
- **WHEN** während eines festen Stunden-/Minuten-Overrides NTP synchronisiert oder die Systemzeit fortschreitet
- **THEN** bleiben die manuellen Instrumentwerte unverändert und nach `time auto` erscheinen beim nächsten Anzeigeupdate die dann aktuellen automatischen Werte

#### Scenario: Übersteuerung umgeht keine Sicherheitsgrenze
- **WHEN** bei aktivem Override die PWM-Ausgabe fehlerhaft abgeschaltet ist oder ein Kanal Vollausschlag anfordert
- **THEN** bleibt eine abgeschaltete Ausgabe deaktiviert und eine betriebsbereite Ausgabe überschreitet weder ihre Kalibrierung noch die bestehenden PWM-Grenzen

#### Scenario: Neustart mit gespeicherten WLAN-Daten
- **WHEN** das Gerät mit aktiven Overrides und persistenten WLAN-Daten zurückgesetzt wird
- **THEN** bleiben die WLAN-Daten verfügbar, beide Overrides sind deaktiviert und bis zur ersten gültigen NTP-Zeit gelten wieder die automatischen Nullwerte
