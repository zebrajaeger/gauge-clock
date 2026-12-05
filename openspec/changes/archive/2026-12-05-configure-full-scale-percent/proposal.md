## Why

Der maximale Zeigerausschlag wird bisher als absoluter PWM-Tickwert konfiguriert und ist damit an die Timerauflösung gekoppelt. Eine Prozentangabe mit Nachkommastellen beschreibt stattdessen direkt das gewünschte Tastverhältnis und bleibt bei einer Änderung der Auflösung verständlich und unverändert gültig.

## What Changes

- **BREAKING**: `GAUGE_HOURS_FULL_SCALE` und `GAUGE_MINUTES_FULL_SCALE` werden durch `GAUGE_HOURS_FULL_SCALE_PERCENT` und `GAUGE_MINUTES_FULL_SCALE_PERCENT` ersetzt; beispielsweise bedeutet `3.94` ein Tastverhältnis von 3,94 %, nicht einen normierten Anteil von 0,0394.
- Prozentwerte werden als `double` verarbeitet; ganzzahlige sowie `float`- und `double`-Literale sind erlaubt.
- Die Firmware berechnet die internen ganzzahligen Duty-Werte aus dem Prozentwert und derselben Auflösung, die der LEDC-Timer verwendet.
- Die bestehende softwareseitige Kalibrierobergrenze des aktuellen Arbeitsstands bleibt als auflösungsunabhängige Prozentgrenze erhalten; ungültige Werte deaktivieren beide Ausgänge.
- Beispielkonfiguration, Migrationshinweise und Tests werden angepasst. Die nominale Standardkalibrierung wird als `3.94` % angegeben.

## Capabilities

### New Capabilities

Keine.

### Modified Capabilities

- `pwm-gauge-output`: Prozentbasierte Vollausschlagkalibrierung, auflösungsabhängige Tickumrechnung und konsistente Grenzen für beide Instrumente.

## Impact

Betroffen sind `src/settings.h`, `src/gauge_logic.h`, `src/esp_pwm.cpp`, deren Aufrufstellen in `src/main.cpp`, `config.example.h`, Dokumentation und Host-/Buildtests. Bestehende private `config.h`-Dateien benötigen eine explizite Migration; alte Makros dürfen nicht stillschweigend ignoriert oder als Prozent interpretiert werden. Neue Bibliotheken oder Hardwareänderungen sind nicht erforderlich. Der parallele Change `configure-gauge-output-pins` und vorhandene uncommittete Änderungen bleiben erhalten.
