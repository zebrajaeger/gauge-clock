## Why

Zum Abgleich der beiden Instrumente müssen feste Stunden- und Minutenwerte unabhängig von NTP und WLAN einstellbar sein, ohne dafür eine Spezialfirmware zu bauen. Außerdem sollen WLAN-Zugangsdaten über die vorhandene serielle Schnittstelle eingerichtet werden können und einen Neustart überstehen.

## What Changes

- Ein gemeinsames, nichtblockierendes CLI an Serial mit 115200 Baud, Hilfe, Status und verständlichen Erfolgs-/Fehlermeldungen einführen; `wifi setup` und `wifi cancel` bleiben erhalten.
- Mit `time set <hours> <minutes>` beide Instrumentwerte fest übersteuern: ganze Stunden 0–24 und ganze Minuten 0–60 einschließlich Vollausschlag. Mit `time hour <hours>` beziehungsweise `time minute <minutes>` jeden Kanal unabhängig übersteuern; nicht übersteuerte Kanäle bleiben im Automatikbetrieb.
- Übersteuerungen bleiben unverändert aktiv, bis `time auto` sie gemeinsam widerruft oder das Gerät neu startet. Sie liegen ausschließlich im RAM; NTP und Systemzeit werden nicht verstellt.
- Mit `wifi set "<ssid>" "<password>"` einen vollständigen Zugangsdaten-Satz asynchron prüfen und nach erfolgreicher Verbindung persistent speichern; dasselbe NVS-Format, dieselben Validierungs- und Fehlerregeln wie beim bestehenden Portal verwenden.
- Keine Passwörter oder kompletten Eingabezeilen ausgeben; begrenzte Eingabepuffer, robuste Fehlerbehandlung und automatisierte Tests vorsehen.

## Capabilities

### New Capabilities

- `serial-control-cli`: Serielle Befehle, Syntax, Hilfe/Status, flüchtige kanalweise Übersteuerung und persistente WLAN-Einrichtung über den bestehenden Credential-Ablauf.

### Modified Capabilities

- `network-gauge-clock`: Vorrang manuell übersteuerter Instrumentkanäle vor der automatischen Zeitabbildung, auch ohne gültige NTP-Zeit, und Rückkehr zur bestehenden Automatik nach Widerruf oder Reset.

## Impact

- `src/main.cpp`: CLI-Tick und Auswahl der effektiven Instrumentanteile vor der bestehenden PWM-Ausgabe.
- Neue host-testbare CLI-/Übersteuerungslogik und dünne Serial-Anbindung; `src/wifi_portal.h`/`.cpp`: bisherigen Serial-Leser ablösen und kontrollierte Befehlsmethoden bereitstellen.
- Vorhandene `portal::Controller`-Validierung und `CredentialStore` für Serial und Web gemeinsam nutzen; keine zweite NVS-Ablage oder neuen Bibliotheken.
- `tests/`, `README.md` und gegebenenfalls Bedienungsdokumentation um Befehle, Sicherheitsgrenzen und Neustartverhalten erweitern.
- PWM-Kalibrierung, elektrische Begrenzung, Konfigurationsdateien und bestehende Experiment-Builds nicht funktional erweitern. Keine Implementierung in diesem Planungsschritt.
