#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println();
    Serial.println("ESP32-S2 hello world");
}

void loop() {
    static uint32_t n = 0;
    Serial.print("hello ");
    Serial.println(++n);
    delay(1000);
}
