## 1. Credential-Speicher und WLAN-Zustände

- [x] 1.1 Versionierten, längengeprüften NVS-Credential-Record und testbare Speicherabstraktion implementieren; einzelner Blob, Commit-Prüfung und Behandlung ungültiger Datensätze ohne Credential-Logs.
- [x] 1.2 Credential-Priorität NVS vor Build-Konfiguration vor Setup integrieren; `config.h` und deren Git-Ausschluss unverändert erhalten, WiFi-Auto-Persistenz deaktivieren.
- [x] 1.3 Gemeinsamen WLAN-Ablauf für STA-Retry, Portal, Scan und Kandidatversuch einrichten; konkurrierende Moduswechsel durch bisherigen `EspNetwork::connect()` verhindern.
- [x] 1.4 Portal sofort ohne Credentials und nach 60 s ununterbrochenem WLAN-Ausfall starten; `wifi setup` und `wifi cancel` als begrenzte serielle Kommandos ergänzen, reinen NTP-Ausfall ausnehmen.
- [x] 1.5 NTP-Start und Holdover bei Portal-/Netzwechsel erhalten; sekündliche Zeit-/PWM-Aktualisierung und bestehende Fehlerabschaltung unabhängig weiterführen.

## 2. AP und Captive-Erkennung

- [x] 2.1 Gerätebezogene AP-SSID und zufälliges persistentes WPA2-Setup-Passwort ab 12 Zeichen implementieren; Passwort ausschließlich lokal zur Setup-Anmeldung anzeigen, nie Heim-WLAN-Passwort ausgeben.
- [x] 2.2 SoftAP/DHCP auf 192.168.4.1 und AP+STA-Lebenszyklus umsetzen; HTTP/DNS-Zugriff auf Setup-Schnittstelle einschränken und nach Abschluss vollständig stoppen.
- [x] 2.3 Wildcard-DNS, Android-/Apple-/Windows-HTTP-Probes, kanonischen Redirect und manuelle Startseite ohne Redirect-Schleife implementieren; HTTPS nicht abfangen und API-Fehler nicht in HTML umleiten.

## 3. Scan, Oberfläche und API

- [x] 3.1 Asynchronen Scan mit Cache, 10-s-Drosselung, Busy-Zustand und maximal 30 Einträgen ergänzen; gleiche SSIDs nach stärkstem RSSI deduplizieren, absteigend sortieren und leere SSIDs auslassen.
- [x] 3.2 Lokal eingebettete mobile Oberfläche mit Signalliste, Sicherheitskennzeichnung, frei eingebbarer SSID, Passwort, Scan-Aktualisierung und Statusanzeige erstellen; SSID-Übernahme ohne Byteverlust und XSS-sichere Darstellung sicherstellen.
- [x] 3.3 Begrenzte HTTP/API-Requests, SSID-/Passwortvalidierung, Portal-Token, Host-/Origin-Prüfung und No-Store-Antworten einrichten; Secrets weder in URLs noch Statusantworten oder vorbefüllten Feldern verwenden.
- [x] 3.4 Asynchronen 15-s-Kandidatverbindungsversuch mit IP-Prüfung implementieren; parallele Kandidaten abweisen, bei Fehler altes NVS behalten und normale vorherige Verbindung wieder versuchen.
- [x] 3.5 Nur erfolgreiche Kandidaten transaktional speichern; Speicherfehler sichtbar behandeln und nach erfolgreichem Commit 10 s Bestätigung sowie geordnetes Schließen von AP/DNS/HTTP ausführen.

## 4. Automatisierte Validierung

- [x] 4.1 Hosttests für Quellenpriorität, fehlerhaften NVS-Record, Kandidat-Timeout, fehlgeschlagenen Commit, Neustart und unveränderte Alt-Credentials ergänzen.
- [x] 4.2 Zustands-/Regressionstests für sofortiges Setup, 60-s-Fallback, NTP-only-Ausfall, Retry, Cancel, 10-s-Abschluss, Holdover und PWM-Grenzen ausführen.
- [x] 4.3 Scan-/API-Tests für RSSI-Sortierung, Duplikate, Sonderzeichen/SSID-Bytes, manuelles Netz, offene Netze, Payload-Limits, Token/Origin, Busy und geheimefreie Antworten ergänzen.
- [x] 4.4 Browsertests mit simulierten Scan-/Statusdaten für mobile Ansicht, Listenauswahl, manuelle SSID, Passwortübermittlung, Fehler und Erfolg ausführen; keine echten Credentials in Screenshots/Artefakten speichern.
- [x] 4.5 ESP32-Build ohne lokale Konfiguration und mit isolierten Dummy-Credentials ausführen; Flash/RAM, keine externe Asset-Abhängigkeit und Erhalt von COM10, PWM- und Monitorparametern prüfen.

## 5. Hardwareabnahme und Dokumentation

- [x] 5.1 README um Setup-Passwort, Smartphone-Verbindung, manuelle IP, SSID-Auswahl, NVS-Priorität, Fehlerbehebung, serielle Wiederöffnung, HTTP/NVS-Sicherheitsgrenzen und Rollback ergänzen.
- [x] 5.2 Vor Hardwareupload Instrumentzustand bestätigen lassen; WLAN-Adapter und aktuelle Host-Verbindung prüfen, LAN-Route dokumentieren und für erlaubten PC-WLAN-Test temporäres AP-Profil ohne Passwortauslesung vorhandener Windows-Profile verwenden. (Ausdrückliche Freigabe; AX200 vorher/nachher getrennt, Ethernet aktiv, eigenes Profil entfernt.)
- [ ] 5.3 Auf dem realen ESP32 AP-Verbindung über PC-WLAN, DNS/HTTP-Probes, SSID-Liste, manuelle Eingabe, falsches Passwort und erfolgreiche Speicherung/Neustart prüfen; dabei LAN, DNS, Default-Route und ICS unverändert lassen, temporäres Profil entfernen und vorherigen WLAN-Zustand wiederherstellen.
- [x] 5.4 Automatisches Android-/iOS-Captive-Fenster gesondert mit Smartphone prüfen oder ausdrücklich als nicht geprüft dokumentieren; Taktstabilität/NTP/Holdover während Portalbetrieb und verbleibende Funk-/Instrumentgrenzen festhalten. (Smartphone und elektrische Messungen ungeprüft; 70 gültige serielle PWM-/Zeitzyklen, Holdover und NTP nach Neustart erfolgreich.)
- [x] 5.5 Testergebnisse einschließlich nicht durchgeführter Hardwaretests dokumentieren und `openspec validate add-wifi-captive-portal --strict` ausführen.

Abnahmehinweis zu 5.3: AP, HTTP-Captive-Probe, Scan, manuelle SSID, falsches Passwort,
gültiger Commit, automatisches Schließen und Neustart sind hardwaregeprüft.
DNS/UDP53 bleibt offen: kein Eingang am Gerät bei PC-Test, mögliche Host-/VPN-Filterung
nicht ohne weitere Eingrenzung bestätigt. Keine VPN-/Firewall-Konfiguration verändert;
Aufgabe deshalb bewusst nicht vollständig abgehakt. Testprofil entfernt, WLAN getrennt.
