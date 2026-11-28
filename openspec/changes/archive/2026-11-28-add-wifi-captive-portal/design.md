## Context

Die Uhr verwendet Arduino-ESP32 3.3.12, einen zeitgesteuerten WLAN-/NTP-Ablauf und begrenzte PWM an GPIO25/26. WLAN-Daten stammen bislang ausschließlich aus der optionalen, ignorierten `config.h`. Das Portal muss diesen Ablauf erweitern, ohne PWM-Begrenzung, Holdover oder den sekündlichen Takt zu blockieren. `proposal.md` beschreibt den Umfang; die bestehende Capability `network-gauge-clock` benötigt zwei geänderte Anforderungen.

## Goals / Non-Goals

**Goals:** Smartphone-Setup ohne Flashen, automatische Portal-Erkennung soweit vom Client unterstützt, SSID-Scan nach RSSI, manuelle SSID, Passwort, getestete persistente Credentials und erreichbarer Fehlerzustand.

**Non-Goals:** Kein Internetrouter, keine Windows-Internetfreigabe, keine HTTPS-Interception, kein Webzugriff auf Passwörter, keine Enterprise-/5-GHz-WLAN-Unterstützung, keine Änderung der Instrumentelektrik oder NTP-Zeitzonenoberfläche.

## Decisions

### Native Arduino-Komponenten und Zustandsmodell

`Preferences`, WiFi, ein an die AP-IP gebundener `NetworkServer` und `NetworkUDP` verwenden statt einer zusätzlichen WiFiManager-Abhängigkeit. Die vom Nutzer bestätigte Anpassung ersetzt `WebServer`/`DNSServer`: deren Standardparser liest POST-Bodies vor der Handlerprüfung ein und DNS bindet an alle Interfaces. Der eigene schrittweise HTTP-Eingang begrenzt Header auf 2048 Bytes, Body auf 1024 Bytes, Bearbeitung auf 256 Requestbytes pro Loop und einen Client auf 2 Sekunden; Antworten werden nichtblockierend in begrenzten Stücken gesendet. DNS bearbeitet höchstens ein Paket bis 512 Bytes pro Loop und bindet ausschließlich an die AP-Adresse. Kleine getrennte Module kapseln Credential-Speicher, Scanaufbereitung und Portalzustände; reine Logik bleibt mit Test-Doubles testbar. Seiten/Styles/Skripte liegen im Firmwareimage, ohne CDN oder separates Flash-Dateisystem.

Zustände: normaler STA-Verbindungsaufbau, Portal aktiv, Scan läuft, Kandidat wird geprüft, Bestätigung, Portal geschlossen. Genau eine Komponente besitzt WLAN-Moduswechsel und Verbindungsversuche; das bisherige `EspNetwork::connect()` darf im Portalbetrieb nicht mehr unkoordiniert `WIFI_STA` erzwingen. Auswertung per `tick()` und WiFi-Events, keine Warteschleife in HTTP-Handlern. Begrenzte HTTP-Read-/Request-Zeiten, Payloads und Clientzahl verhindern unbeschränkte Blockierung der Uhrenlogik.

Ohne nutzbaren Credential-Satz sofort Portal öffnen. Mit Credentials zuerst normal verbinden, nach 60 Sekunden ununterbrochener Nichterreichbarkeit auf `WIFI_AP_STA` erweitern; 15-s-Verbindungsfenster und 30-s-Retry-Abstand bleiben für normale Versuche erhalten. Ein reiner NTP-Ausfall öffnet kein Portal. Serielle Zeile `wifi setup` öffnet Setup auch bei funktionierendem WLAN. Damit lässt sich die Einrichtung mit bestehender `config.h` testen, ohne Geheimnisse zu verändern.

### Setup-AP und Zugriffsschutz

SSID `GaugeClock-XXXXXX` aus einem nicht geheimen Gerätesuffix; IP/Gateway 192.168.4.1/24 mit DHCP. Beim ersten Setup ein zufälliges gerätespezifisches WPA2-Passwort aus mindestens 12 alphanumerischen Zeichen erzeugen und in separatem NVS-Eintrag aufbewahren; nicht aus der MAC ableiten und nicht als allgemeines Default-Passwort hardcoden. Passwort nur bei expliziter Setup-Öffnung auf der lokalen seriellen Konsole anzeigen, niemals in HTTP-Status/Scanantworten. Dies ist eine gezielte Ausnahme für das neu erzeugte AP-Zugangspasswort, nicht für das Heim-WLAN-Passwort. README erläutert den einmaligen USB-Zugriff beziehungsweise das sichere Notieren des Setup-Passworts. Keine zusätzliche Anmeldung auf der Webseite nach WPA2-Assoziation erforderlich.

Setup bleibt bis erfolgreicher Einrichtung oder expliziter serieller Zeile `wifi cancel` erreichbar. Nach erfolgreichem Speichern 10 Sekunden Bestätigungszeit, danach DNS/HTTP stoppen und SoftAP abschalten. Explizites Öffnen dient als physischer/lokaler Zugang; keine dauerhaft erreichbare Konfigurationsseite auf der STA-Schnittstelle. Serverzugriff auf AP-Interface einschränken beziehungsweise eingehende lokale Zieladresse prüfen, insbesondere bei AP+STA-Betrieb.

### Captive-Erkennung ist Best Effort

DNS auf UDP 53 beantwortet beliebige A-Namen mit 192.168.4.1. HTTP auf Port 80 leitet fremde Hosts/unbekannte GET-Pfade und gängige Android-/Apple-/Windows-Probes zur kanonischen Portal-URL um; die kanonische Startseite liefert 200 ohne Redirect-Schleife. Eigene API- und Fehlerpfade nicht in HTML-Redirects umwandeln. Kein TLS-Server und kein Versuch, HTTPS/HSTS zu kapern. Mobilbetriebssysteme entscheiden selbst, ob ein Captive-Fenster erscheint; manuelles `http://192.168.4.1` ist gleichwertiger Fallback. Das Setup-Netz bietet bewusst keinen Internetzugang.

### Scan und mobile Oberfläche

Asynchroner 2,4-GHz-Scan mit Cache, maximal ein Scan gleichzeitig und frühestens alle 10 Sekunden ein neuer Scan. Während Kandidat-Verbindungsversuchen kein neuer Scan. Antworten begrenzen, beispielsweise auf 30 sichtbare SSIDs. Gleiche SSID-Bytes deduplizieren, jeweils stärksten RSSI behalten, absteigend nach RSSI sortieren; Gleichstand deterministisch nach SSID. Leere/versteckte SSIDs nicht als auswählbare Leerzeilen darstellen. Deren Eingabe erfolgt über das gleichberechtigte freie SSID-Feld. Scanfehler und leere Liste dürfen manuelle Einrichtung nicht verhindern.

Mobilseite mit Viewport, beschriftetem SSID-Textfeld, Liste/Schaltflächen zum Übernehmen, RSSI in dBm und Kennzeichnung offener/geschützter Netze, Passwortfeld und optionalem Anzeigen-Schalter, Aktualisieren und Verbindungsstatus. Keine externen Assets. SSIDs sind untrusted Daten: kontextspezifisches JSON-/HTML-Escaping, im DOM `textContent` statt `innerHTML`. Bei nicht darstellbaren SSID-Bytes keine Byteverluste beim Übernehmen (opaque Scan-ID oder gesonderte Transportkodierung verwenden). UI zeigt nur Netze, deren Sicherheit der gewählte Verbindungsweg unterstützt, oder markiert nicht unterstützte explizit.

### Credential-Transaktion und API

Beispielrouten: GET `/`, GET `/api/networks`, GET `/api/status`, POST `/api/scan`, POST `/api/connect`. Status: idle/scanning/connecting/connected/error, keine Credentials. Formulare an die kanonische IP binden, zufälliges pro Portalstart erzeugtes Token für alle schreibenden Requests verlangen, Origin/Host prüfen, kein CORS-Wildcard, `Cache-Control: no-store`; Token nicht in Redirect-URLs. Limits: Requestbody maximal 1 KiB; SSID 1–32 Bytes ohne NUL, Passwort leer für offene Netze, sonst WPA-Passphrase 8–63 Bytes oder 64 Hexzeichen. Nicht unterstützte Security-Modi klar melden. Keine Passwörter in Querystrings oder Antworten; Passwortfeld nie vorbefüllen.

POST prüft sofort Formate und liefert dann einen asynchronen Jobstatus. Kandidaten nur im RAM halten; parallele POSTs während Verbindungsversuch mit Busy beantworten. WLAN-Auto-Persistenz deaktivieren, damit `WiFi.begin()` Kandidaten nicht unkontrolliert außerhalb der eigenen Transaktion speichert. Verbindungserfolg bedeutet STA-Verbindung plus gültige IP innerhalb 15 Sekunden, nicht erfolgreiche NTP-Antwort. Danach einen versionierten, längengeprüften Credential-Record als einzelnen NVS-Blob speichern und Rückgabewert prüfen. Erst bei erfolgreichem Commit aktive Quelle ersetzen und Bestätigung/Schließung starten. Während Verbindungswechsel bleiben AP/DNS/HTTP bestmöglich verfügbar; gemeinsamer Funkkanal kann kurze Clientunterbrechungen verursachen.

Bei Auth-/Timeout-/Speicherfehler Portal offen lassen, altes NVS nicht überschreiben, Candidate-Passwort verwerfen und vorherige aktive Credentials wieder für normale Verbindungsversuche verwenden. Ein Fehler beim NVS-Schreiben darf keinen Speicherungserfolg melden. Ein einzelner Blob vermeidet gemischte SSID/Passwort-Paare bei Stromausfall; NVS-Commit-Verhalten durch Test-Doubles abdecken. Keine endlosen Flash-Schreibvorgänge bei Retries.

### Credential-Priorität und Uhrenverhalten

Startpriorität: gültiger NVS-Datensatz, sonst nichtleere `config.h`-SSID, sonst Portal ohne STA-Credentials. Ein nicht erreichbarer, aber syntaktisch gültiger NVS-Datensatz fällt nicht still auf ältere Build-Credentials zurück, sondern öffnet nach 60 Sekunden Setup; damit wird ein bewusst gewähltes Netz nicht unbemerkt ersetzt. `config.h`, Kalibrierung, NTP-Server und Zeitzone bleiben unberührt; keine automatische Übernahme von Build-Credentials in NVS.

Vor erster bestätigter NTP-Synchronisation bleiben Instrumente null. Bei bereits gültiger Uhrzeit läuft Holdover während Scan/Portal/Netzwechsel weiter. Nach erfolgreicher STA-Verbindung muss NTP weiterhin starten beziehungsweise weiter synchronisieren. AP-Aufbau oder Portalaktivität allein gilt nie als WLAN-/NTP-Erfolg. Boot-/Zeitgültigkeitsregeln und PWM-Fehlerlatch bleiben erhalten.

## Risks / Trade-offs

- [Captive-Fenster öffnet nicht automatisch] → Probe-Routen und DNS testen, manuelle IP prominent dokumentieren; echten Mobiltest getrennt ausweisen.
- [AP+STA teilt einen Funkkanal] → Scan drosseln, Status-Polling/Reconnect der Seite, kurze Unterbrechungen beim Netzwechsel dokumentieren.
- [Physischer Flash-Zugriff offenbart Credentials] → Keine Verschlüsselungszusage; NVS-/Firmware-Geheimnisse nicht exportieren, Logs und Git ohne Geheimnisse.
- [HTTP ohne TLS im Setup-Netz] → Individuelles WPA2-Passwort, AP-only-Routen, Token, begrenzte Aktivierungszeit nach Erfolg; kein offenes Dauerportal.
- [Zusätzlicher RAM/Flash und langsame HTTP-Clients] → Feste Limits, kurze Handler, asynchrone Arbeit und Build-/Taktmessung; bestehende Partition nicht ungeprüft vergrößern.

## Migration Plan

Bestehende `config.h` bleibt gültig und unangetastet; erstes Flashen ohne NVS verwendet sie wie bisher. Neue Portal-Credentials haben danach Vorrang. Optionales serielles Setup erlaubt Migration ohne Löschen des Geräts. Rückkehr zur alten Firmware ignoriert den neuen NVS-Namespace und verwendet wieder Build-Credentials; keine NVS-Löschung außerhalb des eigenen Namespaces.

Abnahme: zuerst Host-/Browser-Fakes und ESP32-Build ohne Zugang zu lokalen Geheimnissen. Für Hardware vor Upload Instrumente abklemmen beziehungsweise erneut bestätigen lassen. Die vom Nutzer freigegebene PC-WLAN-Schnittstelle darf mit dem Setup-AP verbunden werden; vorher WLAN-Verbindung/Profil notieren, LAN-Route prüfen, temporäres Profil verwenden und hinterher ursprünglichen Zustand wiederherstellen. Keine LAN-/DNS-/Default-Route-Änderungen, kein ICS/Hotspot, keine Passwörter aus Windows-Profilen auslesen. Windows-Browser prüft UI/DNS/HTTP; automatisches Android-/iOS-Captive-Fenster bleibt separater Telefon-Test. Messungen, die nicht möglich sind, ausdrücklich offen lassen.

## Open Questions

Nicht blockierend: tatsächliche Fähigkeiten/Berechtigungen der PC-WLAN-Schnittstelle und Verhalten realer Smartphone-Captive-Assistenten werden bei Abnahme geprüft. Setup-Passwort ist absichtlich nicht öffentlich voreingestellt; dessen lokale serielle Ausgabe dient dem erstmaligen Verbinden.
