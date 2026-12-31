#include <Arduino.h>
#if defined(ESP32)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

#include <AlphaMatrixPixels.h>
#include <driver_wled_udp.hpp>

#include "wled_config.hpp"

namespace {

amp::csMatrixPixels matrix(cWidth, cHeight);

// Logs UDP failures reported by the base driver.
class LoggingWledUdpDriver : public amp::csWledUdpDriver {
public:
    explicit LoggingWledUdpDriver(const char* ipString)
        : amp::csWledUdpDriver(ipString) {}

    void onPacketSendFailed(amp::tMatrixPixelsIndex startIndex, bool beginFailed) override {
        Serial.print("WLED UDP send failed: start=");
        Serial.print(startIndex);
        Serial.print(" stage=");
        Serial.println(beginFailed ? "beginPacket" : "endPacket");
    }
};

// The IP address is intentionally hardcoded for this minimal example.
LoggingWledUdpDriver wled(cWledIpAddress);

constexpr uint32_t kColorChangeMs = 1000;
constexpr uint8_t kColorsCount = 8;
const amp::csColorRGBA kColors[kColorsCount] = {
    {255, 255, 0, 0},    // red
    {255, 255, 128, 0},  // orange
    {255, 255, 255, 0},  // yellow
    {255, 0, 255, 0},    // green
    {255, 0, 255, 255},  // cyan
    {255, 0, 0, 255},    // blue
    {255, 255, 0, 255},  // magenta
    {255, 255, 255, 255} // white
};

void fillMatrix(const amp::csColorRGBA& color) {
    for (amp::tMatrixPixelsCoord y = 0; y < cHeight; ++y) {
        for (amp::tMatrixPixelsCoord x = 0; x < cWidth; ++x) {
            matrix.setPixelRewrite(x, y, color);
        }
    }
}

void connectWiFi() {
    Serial.printf("Connecting to %s", cWifiSsid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(cWifiSsid, cWifiPassword);

    while (WiFi.status() != WL_CONNECTED) {
        delay(250);
        Serial.print('.');
    }

    Serial.println();
    Serial.print("Connected, IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("WLED UDP target: ");
    Serial.print(wled.ip);
    Serial.print(':');
    Serial.println(wled.port);
}
void logStarted() {
    // Keep startup diagnostics simple for ESP32, ESP32-S2, and ESP8266.
    Serial.println();
    Serial.println("WledUdpSolidColor started");
    Serial.println("Settings are hardcoded in wled_config.hpp");
    Serial.print("matrix: ");
    Serial.print(matrix.width());
    Serial.print("x");
    Serial.println(matrix.height());
    Serial.print("send interval: ");
    Serial.println(kColorChangeMs);
}

} // namespace

void setup() {
    Serial.begin(115200);
    delay(1000);
    logStarted();

    connectWiFi();

    wled.set_port(cWledUdpPort);
    // A new frame is needed only once per second, when the color changes.
    wled.set_send_interval_ms(kColorChangeMs);
    wled.set_mapping(cMappingPattern);
}

void loop() {
    static uint8_t colorIndex = 0;
    // Unsigned wrap makes the first color appear immediately after setup().
    static uint32_t lastChangeMs = 0u - kColorChangeMs;

    const uint32_t nowMs = millis();
    if (nowMs - lastChangeMs >= kColorChangeMs) {
        lastChangeMs = nowMs;

        fillMatrix(kColors[colorIndex]);

        Serial.print("color: ");
        Serial.print(colorIndex + 1);
        Serial.print('/');
        Serial.println(kColorsCount);

        colorIndex = (colorIndex + 1) % kColorsCount;
    }

    // The driver sends the current matrix by its own timer.
    wled.tick(matrix);
}
