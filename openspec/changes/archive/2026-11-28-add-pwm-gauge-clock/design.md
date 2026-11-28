## Context

Vorhanden ist ein getestetes Arduino-/PlatformIO-Grundgerüst für den klassischen ESP32, Arduino-ESP32 3.3.12, Upload und Monitor an COM10. Zwei Drehspulinstrumente besitzen laut Nutzer 100 µA Vollausschlag und ungefähr 1300 Ω Innenwiderstand. Der Nutzer bestätigt den experimentellen Direktanschluss ohne Serienwiderstand, 24-Stunden-Anzeige und WLAN/NTP. `proposal.md` definiert den Umfang.

## Goals / Non-Goals

**Goals:** Zwei getrennte, fein aufgelöste Anzeigen; NTP-synchronisierte lokale Zeit; begrenzte Ausgänge und nachvollziehbare Fehlerzustände; keine Zugangsdaten in Git.

**Non-Goals:** Kein elektrischer Überlastungsschutz durch Software, kein automatischer Vollbereichssweep, kein Webportal, keine externe RTC, keine garantierte Zeit nach stromlosem Neustart, keine garantierte mechanische 20-Bit-Genauigkeit.

## Decisions

### LEDC explizit konfigurieren

ESP-IDF-LEDC direkt aus Arduino nutzen, damit Timer, Taktquelle und zwei Kanäle eindeutig festgelegt sind. Ein gemeinsamer High-Speed-Timer verwendet `LEDC_USE_APB_CLK`, 20 Bit und zunächst 50 Hz; Ausgänge nicht invertiert an GPIO25 (Stunden) und GPIO26 (Minuten), je Instrument zwischen GPIO und GND. GPIOs früh Low setzen, Kanäle mit Duty null initialisieren. Rückgabewerte und tatsächliche Frequenz prüfen; bei Fehler beide Ausgänge Low halten, Teilinitialisierung zurückbauen und Diagnose melden. Kein stiller Fallback auf geringere Bitzahl. Arduino-LEDC-Wrapper wäre kürzer, erschwert aber die explizite Kontrolle des gemeinsamen Timers.

Bei 80 MHz gilt maximal ungefähr 76,3 Hz für 20 Bit; 50 Hz benötigt einen Teiler von rund 1,526. Die konkrete API-Konfiguration wird gegen die installierten Header und den Build geprüft. Messung am unbelasteten Ausgang muss Frequenz, Auflösung und Duty bestätigen; bei unruhigen Zeigern wird ein späterer Wechsel von Frequenz/Auflösung separat entschieden.

### Nominaler Duty-Bereich und Kalibrierung

Resistives Modell: Vollausschlagspannung 0,0001 A × 1300 Ω = 0,13 V; Duty-Anteil 0,13 / 3,3 ≈ 0,0393939. Mit einer Periode von 2^20 Ticks ergibt das als abgerundete softwareseitige Obergrenze **41306 Ticks**, etwa 3,94 %. Die Hardware-Grenze 2^20 wird nie geschrieben. Der nutzbare Stellbereich umfasst damit nur ungefähr 15,3 Bit, unabhängig von der mechanischen Auflösung.

Reine Funktion bildet einen normierten Wert auf einen pro Instrument konfigurierbaren Vollausschlag-Duty ab. Kalibrierwerte dürfen nur zwischen null und 41306 liegen; ungültige Einstellungen deaktivieren beide Ausgänge statt die Grenze hochzusetzen. Nichtendliche Eingaben führen zu null, sonst wird auf [0,1] begrenzt. Jede Hardware-Schreibstelle verwendet dieselbe Begrenzung. Initiale Kalibrierung nur nach unten; höhere Grenzen sind kein Laufzeitparameter. Kein Einschalt-Sweep.

Diese Grenze ist keine garantierte Stromgrenze: Spuleninduktivität, PWM-Spitzen, Versorgungstoleranzen und thermische Belastung sind unbekannt. Dauerhaftes High entspräche resistiv ungefähr 2,54 mA. Ohne Widerstand oder andere Hardwarebegrenzung können Fehler die Instrumente beschädigen; Start/Reset/Boot sind nicht vollständig softwarekontrollierbar. Ein Oszilloskop-/Strommessaufbau an geeigneter Ersatzlast geht einem vorsichtigen Instrumententest voraus. Verdrahtung, Schutzbedarf gegen induktive Transienten und zulässige Pulsbelastung müssen vor dauerhafter Nutzung bewertet werden.

### Lokale Konfiguration ohne Repository-Geheimnisse

`config.example.h` im Projektstamm enthält ausschließlich Platzhalter und benannte Einstellungen für SSID, Passwort, NTP-Server, POSIX-Zeitzone und beide Vollausschlag-Dutys. Nutzer kopiert sie zu `config.h`; `.gitignore` erhält den root-verankerten Eintrag `/config.h`. Ein Include-Pfad im PlatformIO-Profil macht den Header erreichbar. `__has_include` erlaubt Builds ohne lokale Datei: leere Credentials, Netzwerk deaktiviert, Instrumente null, aussagekräftiger Hinweis ohne Geheimnisse. Beispielwerte für WLAN sind leer; offene WLANs mit leerem Passwort bleiben bei gesetzter SSID möglich. Es werden keine echten Credentials erzeugt, protokolliert oder für Tests benötigt.

Zugangsdaten sind Build-Zeit-Konfiguration, nicht Laufzeit-Dateisystemdaten. Sie landen bei konfiguriertem Build im Firmwareimage; `.gitignore` verhindert weder bereits getrackte Dateien noch Weitergabe von Images. README erläutert diese Grenze und `git check-ignore config.h`. Kein automatisches Erzeugen oder Überschreiben einer vorhandenen lokalen Datei.

### NTP-Zeit und Zustandsmodell

Arduino-WiFi und SNTP nutzen, zum Beispiel `configTzTime`. Standardserver `pool.ntp.org`, Standardzeitzone `CET-1CEST,M3.5.0,M10.5.0/3` für Europe/Berlin; beides konfigurierbar. UTC-Systemzeit wird mit `localtime_r` umgerechnet. Keine festen UTC-Offsets als Sommerzeitersatz.

Zustände: unkonfiguriert, WLAN verbindet, NTP wartet, Zeit gültig, PWM-Fehler. Ereignisse und kurze Statusmeldungen über bestehenden Monitor; niemals Passwort oder Headerinhalt ausgeben. Verbindungsversuche und erneute Versuche laufen zeitgesteuert ohne endlose Warte-Schleifen; initiales Ziel: 15 s Verbindungsfenster und 30 s Retry-Abstand. Zeitgültigkeit erst nach bestätigter SNTP-Synchronisation dieser Boot-Sitzung, nicht nur anhand einer plausiblen Epoch-Zahl. Nach 30 s ohne erste NTP-Antwort Status melden, Ausgänge null lassen und weiter auf Synchronisation warten. SNTP synchronisiert anschließend periodisch nach.

Nach erster Synchronisation läuft die Systemzeit bei WLAN-Ausfall weiter, und die Anzeige bleibt aktiv (Holdover ohne Genauigkeitsgarantie). Wiederverbindung läuft parallel; bei Neustart oder Fehler beim Auslesen der Zeit gehen beide Ausgänge auf null. NTP-Sprünge sowie Sommerzeitwechsel werden direkt übernommen.

### Abbildung der Instrumente

Sekündliches Update mit lokaler Uhrzeit: Stundenanteil `(h*3600 + m*60 + s)/86400`, Minutenanteil `(m*60 + s)/3600`. Skalen sind 0–24 Stunden und 0–60 Minuten; 12:00 entspricht halbem Stundenbereich, 30 Minuten dem halben Minutenbereich. 24 beziehungsweise 60 ist die obere Skalenmarke, kein zusätzlicher Zeitwert: beim Tages-/Stundenwechsel Rücksprung auf null. Keine Sprungbegrenzung oder animierte Kalibrierfahrt. Berechnungen bleiben von Hardware und Netzwerk getrennt und auf dem Host testbar.

## Risks / Trade-offs

- [Instrumentenschaden trotz Duty-Limit] → Risiko ausdrücklich dokumentieren; kontrollierte Messung, kein unbeauftragter Upload/Sweep, Hardwarebegrenzung bleibt empfohlene robuste Lösung.
- [50-Hz-PWM verursacht Zittern oder Geräusche] → Erst unbelastet messen, dann vorsichtig prüfen; keine automatische Änderung der Timerparameter.
- [Netz/NTP nicht erreichbar oder manipuliert] → Ohne initiale Synchronisation null; Retry und Status, später Holdover. Öffentliches NTP ist keine authentifizierte Zeitquelle.
- [Credentials in Git oder Firmwareweitergabe] → Root-Ignore, Beispiel ohne Geheimnisse, keine Logs mit Credentials; Images und bestehendes Tracking separat beachten.
- [Konfigurationsloser Build wirkt inaktiv] → Explizite serielle Anleitung zum Kopieren der Beispieldatei.

## Migration Plan

Module, Beispiel und Ignore-Regel hinzufügen; konfigurationslosen Build und Hosttests zuerst prüfen. Lokale Zugangsdaten richtet ausschließlich der Nutzer ein. Bestehende Upload-/Monitorparameter erhalten. Hardwareprüfung zunächst ohne Instrumente und nur nach ausdrücklicher Freigabe; danach gemessene Kalibrierung und Zeigerverhalten dokumentieren. Rollback auf vorherige Firmware nur nach Abklemmen der Instrumente beziehungsweise Prüfung ihrer GPIO-Zustände; lokale `config.h` weder löschen noch committen.

## Open Questions

Nicht blockierend für Implementierung: reale Versorgungsspannung, Spuleninduktivität, zulässige Pulsbelastung und mechanische Ruhe bei 50 Hz müssen gemessen werden. GPIO25/26 und Europe/Berlin sind dokumentierte Startvorgaben. Diese Planung behauptet keine elektrische Freigabe des Direktanschlusses.
