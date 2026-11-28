#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    Serial.println("\033[32mGauge Clock: ESP32 DevKit V1 ready.\033[0m");
}

void loop() {
    Serial.printf("Alive | uptime: %lu ms\n", millis());
    delay(1000);
}
