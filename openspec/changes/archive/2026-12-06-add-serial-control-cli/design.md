## Context

Die ESP32-Arduino-Firmware verwendet Serial mit 115200 Baud. `WifiPortal::serialCommands()` liest bisher ausschließlich `wifi setup` und `wifi cancel`; `WifiPortal::tick()` betreibt parallel Portal und `portal::Controller`. Dieser validiert Credentials, testet Kandidaten asynchron und speichert erfolgreiche Paare über `CredentialStore` als versionierten Blob in NVS (`gauge-wifi/credentials`).

`main.cpp` bildet gültige lokale Zeit sekündlich auf `gauge::Fractions` und danach über `gauge::Outputs` auf begrenzte PWM ab. `timeFractions()` akzeptiert echte Uhrzeit (0–23/0–59/0–59), nicht die Skalenendpunkte 24 und 60. Die manuelle Instrumentsteuerung muss deshalb vor der PWM-Ausgabe, aber getrennt von Systemzeit und Zeitvalidierung liegen.

## Goals / Non-Goals

**Goals:**
- Feste, kanalweise Instrumentwerte einschließlich Vollausschlag lokal setzen und gemeinsam widerrufen.
- Keine Übersteuerung nach Reset; persistente WLAN-Daten über denselben sicheren Ablauf wie im Portal.
- Ein einziger Serial-Leser, begrenzte Ressourcen und host-testbare Logik ohne neue Bibliotheken.
- Bestehende Portalbefehle und automatische Uhrfunktion erhalten.

**Non-Goals:**
- Systemuhr, Datum, Zeitzone, NTP-Server oder Kalibrierparameter per CLI ändern.
- Eine laufende manuelle Ersatz-Uhr, Kommandohistorie, Terminal-Editor, Netzwerk-Shell oder Zugangskontrolle an UART.
- WLAN-Daten ungeprüft speichern oder eine zweite Credential-Ablage einführen.
- Experiment-Modi neu definieren; deren feste Testausgaben bleiben von der normalen Laufzeitfunktion getrennt.

## Decisions

### 1. Gemeinsamer zeilenorientierter Dispatcher

Eine neue kleine CLI-Komponente übernimmt allein `Serial.read()`. `WifiPortal` bietet stattdessen schmale Methoden für Setup öffnen, abbrechen, Credential-Paar einreichen und einen geheimnisfreien Status. Tokenisierung, Zeilenpuffer und Befehlsvalidierung sind Arduino-unabhängig testbar; Hardwarezugriff geschieht über einen dünnen Adapter.

Das CLI verarbeitet höchstens 64 Eingabebytes pro Loop und maximal 256 Bytes pro Zeile ohne Zeilenabschluss. LF und CRLF schließen eine Zeile ab. Überlange Zeilen werden bis LF vollständig verworfen; genau eine generische Fehlermeldung folgt, niemals ein ausführbarer Rest. Leere Zeilen werden ignoriert. Keine Eingabe wird gespiegelt oder als Fehlerdetail wiederholt. Bekannte Befehle mit falscher Argumentzahl oder ungültigen Werten verändern keinen Zustand.

Alternative: zweiter Serial-Leser neben `WifiPortal`. Verworfen, weil beide Leser sich Bytes entziehen würden. Eine blockierende `readStringUntil()`-Shell wird wegen der Netzwerk- und Ausgabe-Ticks nicht eingesetzt.

### 2. Explizite Befehle und strikte Syntax

- `help`: Befehle, Bereiche und Beispiele mit erfundenen Daten.
- `status`: NTP-/Zeitgültigkeit, Automatik/Übersteuerung je Kanal, effektive Werte, PWM-Bereitschaft sowie WLAN-Verbindungs- und Einrichtungsphase; niemals Passwort oder rohe Eingabe.
- `time set <hours> <minutes>`: beide Override-Werte atomar setzen.
- `time hour <hours>` / `time minute <minutes>`: nur den benannten Override setzen beziehungsweise ersetzen.
- `time auto`: beide Overrides löschen, idempotent.
- `wifi set "<ssid>" "<password>"`: beide Argumente zwingend doppelt zitiert; `\"` und `\\` repräsentieren Anführungszeichen und Backslash, andere Escape-Sequenzen sind ungültig. Leerzeichen innerhalb der Argumente bleiben unverändert. `""` ist ein leeres Passwort für ein offenes Netz.
- `wifi setup` und `wifi cancel`: bestehendes Verhalten erhalten.

Zahlen bestehen ausschließlich aus dezimalen Ziffern, Stunden liegen in 0–24, Minuten in 0–60. Keine Dezimalbrüche, Vorzeichen, nachfolgenden Zeichen oder stilles Clamping. WLAN validiert zusätzlich nach bestehenden Byte-/Passphrasenregeln. Steuerzeichen/NUL und unvollständige Quotes werden abgewiesen. Antworten verwenden kurze, klar unterscheidbare Erfolgs-, Fehler- und Pending-Meldungen. Die Annahme eines WLAN-Kandidaten ist noch kein Speichererfolg.

Alternative: getrennte SSID-/Passwort-Kommandos. Verworfen, um unvollständige Credential-Paare und unklare Commit-Regeln zu vermeiden.

### 3. Übersteuerung als flüchtige Ausgabeschicht

Der Override-Zustand enthält zwei Aktiv-Flags und zwei ganzzahlige Werte und wird beim Boot deaktiviert initialisiert. Pro Anzeigeupdate wird zunächst der bisherige automatische Anteil bestimmt (oder null ohne gültige Uhrzeit); anschließend ersetzt ein aktiver Override ausschließlich seinen Kanal durch `hours/24.0` beziehungsweise `minutes/60.0`. Der Minuten-Override hat keinen Sekundenfortschritt. Ein inaktiver Kanal bleibt vollautomatisch, einschließlich Nullstellung vor erster Synchronisation.

Setzen und Widerrufen werden spätestens beim nächsten sekündlichen Anzeigeupdate sichtbar. Die normalen Grenzen und Fehlerabschaltung in `gauge::Outputs` bleiben die letzte Instanz; Override aktiviert keine fehlerhaft abgeschaltete PWM. NTP und Holdover laufen unverändert weiter. `time auto` wählt aktuelle automatische Zeit, nicht den Zeitpunkt des Setzens. Es gibt keinen NVS-Schreibpfad für Overrides.

Alternative: `settimeofday()` oder Erweiterung von `timeFractions()` auf 24:60. Verworfen, weil Abgleich keine echte Uhrzeit ist und die normale Uhrzeitvalidierung unverändert bleiben muss.

### 4. Ein gemeinsamer WLAN-Kandidatenablauf

Der CLI-Adapter verwendet dieselbe Validierung und `portal::Controller::submit()` wie HTTP, bei Bedarf nach Öffnen des bestehenden Setup-Ablaufs. Ein belegter Kandidatenablauf wird vor jeder zustandsändernden Aktion als Busy abgewiesen; Serial und Web können einander keinen laufenden Kandidaten ersetzen. Der Setup-AP darf dabei wie im bisherigen Portalablauf laufen; ein zweiter Verbindungsautomat wird nicht eingeführt.

Der Controller verbindet asynchron, wartet maximal 15 Sekunden auf STA plus IP und schreibt erst danach das vollständige Paar über den vorhandenen Store. Serial meldet Annahme und später genau den Abschluss: gespeichert, Verbindungsfehler, Speicherfehler oder Abbruch. Fehlversuche erhalten den bisherigen persistenten Satz. Beim Erfolg bleibt die bestehende 10-Sekunden-Schließphase erhalten; NTP-Erfolg ist keine Voraussetzung. `wifi cancel` behält seine bestehenden Abbruch-/Schließregeln; ein bereits erfolgreich gespeichertes Paar wird nicht rückgängig gemacht. Geheimnisse werden nach Übergabe/Abschluss aus temporären CLI-Puffern bestmöglich gelöscht und nicht in Statusobjekte kopiert.

Alternative: sofortiges NVS-Schreiben ohne Verbindungstest. Verworfen, um die bestehende Schutzregel gegen unbrauchbare gespeicherte Zugangsdaten beizubehalten.

### 5. Tests und Integration

Host-Tests mit Fake-Ein-/Ausgabe, Fake-Radio/Store und kontrollierter Zeit prüfen Parser, Übersteuerung, begrenztes Arbeiten und gemeinsame WLAN-Kandidaten inklusive später Abschlussmeldungen. Die vorhandenen Testskripte werden um die neue Suite ergänzt. Normalfirmware und vorhandene Experiment-Umgebungen müssen weiterhin bauen; automatische Tests verwenden ausschließlich erfundene Credentials. README dokumentiert Terminaleinstellung, Befehle, Persistenzunterschied und Passwortschutzgrenzen.

## Risks / Trade-offs

- [Klartext auf UART beziehungsweise im Terminalverlauf] → Kein geräteseitiges Echo, keine Passwortausgabe; Dokumentation warnt vor Terminalmitschnitten und unverschlüsseltem NVS. Physischer Serial-Zugang gilt als vertrauenswürdig.
- [Diagnoselogs mischen sich mit Antworten] → Kurze vollständige Antwortzeilen ohne interaktiven Prompt; kein Anspruch auf eine exklusive Maschinenprotokoll-Schnittstelle.
- [Konkurrenz zwischen Portal und CLI] → Ein Controller, gemeinsame Busy-Regel, Abschlussmeldung nur für den durch Serial gestarteten Auftrag.
- [24/60 sind keine gültige Uhrzeit] → Als Instrumentwerte dokumentieren und ausschließlich in der Override-Schicht normalisieren; automatische Zeitabbildung bleibt unverändert.
- [Dauernder Eingabestrom verdrängt andere Arbeit] → Byte-Budget pro Tick und begrenzte Puffer; keine blockierende Verbindungs-/Serial-Wartefunktion.
- [Experimentcode hat eigene feste Ausgabeprioritäten] → Funktion für Normalbetrieb implementieren und Experiment-Builds auf Kompilierbarkeit prüfen; kein Vermischen mit Kalibrierexperimenten.

## Migration Plan

Keine NVS-Migration: existierende gespeicherte Credentials und Build-Fallbacks bleiben verwendbar. Neue Firmware normal flashen, Hilfe/Status und Override zunächst ohne Lastwechsel der Konfiguration prüfen. Hardwaretest neuer WLAN-Daten nur mit Zustimmung und Testnetz. Rollback durch vorherige Firmware möglich, weil das Credential-Format unverändert bleibt; manuelle Overrides gehen bei jedem Reset verloren.

## Open Questions

Keine blockierenden Fragen. Die Planung legt feste Instrumentwerte und Persistenz nach erfolgreichem WLAN-Test fest, nicht eine verstellte weiterlaufende Systemuhr oder ungeprüftes Speichern.
