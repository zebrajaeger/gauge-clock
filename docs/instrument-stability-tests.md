# Untersuchung des Zeigerpendelns

Stand: 29.11.2026. Hardwareversuche am ESP32 auf COM10; Beobachtung des
Minuteninstruments durch den Nutzer. Ausgangspunkt war langsames, zeitweise
starkes Pendeln (etwa 5–10 Teile auf einer 0–100-Skala).

## Aufbau und gemeinsame Bedingungen

- GPIO25 Stunden, GPIO26 Minuten; D2/GPIO2 als sichtbare Statusanzeige.
- Instrumente nominal 100 µA Vollausschlag, ca. 1300 Ohm, experimenteller
  Direktanschluss GPIO–GND ohne zusätzlichen Serienwiderstand.
- LEDC: 20 Bit, nominal 50 Hz, APB-Takt; unveränderte Kalibrierung und
  Softwareobergrenze 41306 Ticks. Das ist keine unabhängige Strombegrenzung.
- Soweit nicht anders angegeben feste Anzeige 11:58:00: Minuten-Duty 39929,
  Stunden-Duty 20595. Registerrücklesewerte wurden bei den frühen Offline-Tests
  und beim UART-Test passend beobachtet; keine Messung der realen Pulsform.
- Versuche zeitlich auf fünf Minuten begrenzt; danach Ausgänge abgeschaltet,
  bei den WLAN-Minimaltests auch WLAN aus. LED aus zeigt das Testende.
- Phasen meist 60 Sekunden. Langsames/schnelles LED-Blinken identifiziert die
  Phasen, verändert aber auch geringfügig die elektrische Last.
- Firmware-Basis vor den Versuchen: Commit `9296572`
  (`feat: add WiFi captive portal provisioning`). Lokale Zugangsdaten bleiben
  außerhalb der Dokumentation und Versionsverwaltung.

## Versuche und Beobachtungen

| Versuch | Durchführung | Beobachtung / Einschränkung |
|---|---|---|
| WLAN-Umschaltung und UDP | Feste 11:58-Anzeige, Wechsel zwischen Funk aus und Funk an mit UDP-Verkehr. Bis zu 20 akzeptierte Sendeaufrufe/s, 20480 B/s; gelegentlich `errno=12`. | Sowohl ruhige als auch pendelnde Abschnitte in beiden Funkphasen. Keine eindeutige Zuordnung; akzeptierte Sendeaufrufe beweisen keinen Empfang. |
| Minimal offline | WLAN seit Boot aus, Duty einmal gesetzt. | Sehr ruhig, Nutzer schätzt etwa 0,1 Skalenteile. Entfernte zugleich weitere Netzwerklogik und wiederholte Duty-Schreibzugriffe. |
| HOLD / REWRITE | WLAN aus; 60 s ohne weitere Duty-Schreibzugriffe gegen 60 s mit identischem Duty jede Sekunde. D2 langsam / schnell. | Zeiger stabil. Identische Duty-Updates allein reproduzierten das Pendeln nicht. |
| UART aus / an | WLAN aus, Duty einmal gesetzt; 60 s ohne Übertragung gegen 60 s umfangreiche sekündliche Diagnoseausgabe. Registerlesen und Textformatierung in beiden Phasen gleich. | Zeiger stabil. In erfassten Logs WLAN-Modus 0, nur ein initialer PWM-Schreibvorgang, Soll-/Rücklesewerte passend. Kein separater kontrollierter Test von USB-Versorgung, Masse oder DTR/RTS. |
| WLAN dauerhaft verbunden | Feste 11:58-Anzeige, Duty einmal, kein Portal/NTP/Testverkehr oder laufende UART-Ausgabe. | Zeiger stabil. Einmalige IP-Ausgabe nachgerüstet; vier Pings mit vier Antworten und 0 % Verlust, 73–209 ms. Nutzer beobachtete auch bei eigenen Pings Stabilität. |
| CPU-Zusatzlast | WLAN verbunden; 60-s-Wechsel zwischen Leerlauf und Rechenblöcken auf dem Arduino-Loop-Core, ca. 8 ms Rechnen plus Scheduler-Pause. | Zeiger stabil. Keine gemessene Gesamt-CPU-Auslastung, kein gezielter Lasttest beider Kerne oder aller WLAN-Stack-Pfade. |
| Kontrollierter HTTP-Verkehr | Node.js-LAN-Server, GET `/load`, 16 KiB Antwort, maximal vier Abrufe/s mit nur einer offenen Anfrage. WLAN durchgehend verbunden; 60 s ohne / mit Zusatzverkehr. | Zeiger stabil. Vollständiges Serverprotokoll: 63 abgeschlossene Antworten, 1032192 Byte = 1008 KiB, kurzzeitig vier Antworten/s. Kein dauerhaft hoher Durchsatz. Server-`finish` ist kein Beweis, dass jede Antwort vollständig von der ESP32-Anwendung verarbeitet wurde. |
| Kleine Minutenrampe | WLAN aus; konstant 58:00 gegen sekündlich 58:00–58:59; gleiche Schreibfrequenz in beiden Phasen. | Nutzer sah den Zeiger weiter auf 58. Kleine Bewegung um knapp eine Skalenminute nicht sicher visuell nachgewiesen; Rampenregister nicht separat am Gerät erfasst. Kein belastbarer Nachweis der mechanischen Nachführung aus diesem Versuch. |
| Große Dreiecksfahrt | WLAN aus; Minutenkanal sekündlich von 50 auf 100 % Skala in 60 s, dann zurück in 60 s. D2 schnell aufwärts, langsam abwärts. Stundenkanal konstant. | Nutzer: sieht stabil aus. Ein Ausschlag trat beim Berühren einer Leitung auf. Software-Sollbereich 20653–41306 Ticks; keine elektrische Strommessung. |
| Minimale NTP-Uhr | WLAN/NTP ohne Portal oder zusätzlichen Testverkehr; erst nach Synchronisation echte Uhrzeit und sekündliche Ausgabe auf Instrumente. | Erste Synchronisation seriell erkannt. Nutzer bewertete Ablauf als ungeeignet zur Trennung der Einflüsse: Zeiger zunächst null und erst nach Netzwerkstart auf Zielposition. |
| Gestufter WLAN-/NTP-Start | Zuerst 11:58:00 einmal setzen, 15 s WLAN aus (ein Blitz/s); danach WLAN einschalten (zwei Blitze/s); ab 30 s und vorhandener Verbindung NTP starten (schnell blinkend); bestätigte Synchronisation = Dauerlicht. Zeiger bleibt unverändert, NTP-Zeit wird nicht auf die Instrumente übernommen. | Nutzer konnte keine unerwartete Bewegung sehen. Dauerlicht ist die geräteseitige Sync-Bestätigung; dieser letzte Ablauf wurde nicht zusätzlich seriell vermessen. |

## Erkenntnisse und offene Punkte

1. Das frühere starke Pendeln ließ sich in den gezielten Minimaltests nicht
   zuverlässig reproduzieren. Identische und wechselnde Duty-Werte, UART,
   Zusatzlast auf einem CPU-Kern sowie die geprüften WLAN-/NTP-/HTTP-Abläufe
   waren unter diesen Bedingungen keine ausreichende Erklärung.
2. Das schließt sporadische Fehler oder Wechselwirkungen im vollständigen
   Normalbetrieb nicht aus. Kurze Beobachtungsfenster und visuelle Bewertung
   ersetzen keine Langzeit- oder elektrische Messung.
3. Der Ausschlag beim Berühren einer Leitung ist ein konkreter Hinweis auf
   Verdrahtung/Kontakt, Masse, elektrische Berührungseffekte oder mechanische
   Übertragung. Keine dieser Ursachen ist bereits bewiesen.
4. Kontakte und Verdrahtung bei abgeschalteter Versorgung prüfen und befestigen.
   Danach normalen Betrieb ohne Berühren länger beobachten. Bei Wiederauftreten
   Versorgung, Masse und PWM direkt am Instrument messen; Registerrücklesen
   bestätigt weder Pulsform noch Strom oder Versorgungskonstanz.
5. Direkter GPIO-Anschluss besitzt weiterhin keinen unabhängigen Schutz gegen
   Überstrom oder Reset-/Boot-Effekte; die Softwaregrenze ist keine elektrische
   Freigabe. Hardware-Strombegrenzung bleibt empfohlen.

## Dateien und Rückkehr zum Normalbetrieb

- Opt-in-Umgebungen in `platformio.ini`: `experiment-1158`,
  `experiment-offline`, `experiment-uart`, `experiment-wifi-idle`,
  `experiment-cpu`, `experiment-http`, `experiment-ramp`, `experiment-ntp`.
- Eigenständige Testimplementierungen: `src/experiment_*.h`; frühere
  Funk-Umschaltung zusätzlich makrogeschützt in `src/main.cpp` und
  `src/wifi_portal.*`. Testumgebungen enthalten unterschiedliche, im Verlauf
  angepasste Varianten; die Tabelle dokumentiert auch frühere Zwischenstände.
- HTTP-Server: `tests/traffic_server.cjs`, temporäres lokales Messprotokoll
  `.pio/http-traffic.jsonl` (kein notwendiger versionierter Bestandteil).
  Server beendet sich nach spätestens 15 Minuten selbst.
- Normalbetrieb: `platformio run -e esp32dev -t upload`. Diese weiterhin
  voreingestellte Umgebung definiert keine Experiment-Makros und aktiviert die
  ursprüngliche Uhr mit WLAN/NTP, Captive Portal und sekündlichen Updates,
  ohne zeitgesteuertes Testende. NVS und `config.h` bleiben erhalten.

Am 29.11.2026 wurde `esp32dev` erfolgreich gebaut und auf COM10 hochgeladen;
Flash-Inhalte wurden vom Uploadwerkzeug per Hash geprüft. Anschließende
serielle Kontrolle bestätigte fortlaufende lokale Uhrzeit (`13:00:14` bis
`13:00:17` im dokumentierten Ausschnitt), `time: valid` und `PWM: ready`.
COM10 wurde anschließend freigegeben. Dies bestätigt den Softwarebetrieb,
nicht eine elektrisch vermessene oder visuell bestätigte Zeigerstabilität.
