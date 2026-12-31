#include <Arduino.h>
#if defined(ESP32)
#include <WiFi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#endif

#include <AlphaMatrixPixels.h>
#include <driver_wled_udp.hpp>

#include "wled_config.hpp"

#if (AMP_ENABLE_SETTINGS != 0)
#include <SettingsESP.h>
#endif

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

// The hardcoded IP is the initial target; the web UI can change it at runtime.
LoggingWledUdpDriver wled(cWledTargetIpAddress);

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

#if (AMP_ENABLE_SETTINGS != 0)
SettingsESP sett("AlphaMatrixPixels");

// Runtime-only buffer. Filled from the hardcoded config value in setup().
char wledTargetIpAddress[cWledIpAddressSize] = {};

void applyWledTargetIpAddress() {
    if (!wled.set_ip_from_string(wledTargetIpAddress)) {
        Serial.print("Invalid WLED IP: ");
        Serial.println(wledTargetIpAddress);
        return;
    }

    Serial.print("WLED IP applied: ");
    Serial.println(wled.ip);
}

void buildSettings(sets::Builder& b) {
    b.Input("WLED IP", AnyPtr(wledTargetIpAddress, sizeof(wledTargetIpAddress)));

    if (b.Button("Apply")) {
        applyWledTargetIpAddress();
    }
}

void tickSettings() {
    // Start Settings only after WiFi STA is connected.
    static bool settingsStarted = false;

    if (!settingsStarted && WiFi.status() == WL_CONNECTED) {
        sett.onBuild(buildSettings);
        // captive=false: regular web UI on the station network.
        sett.begin(false);
        settingsStarted = true;

        Serial.print("settings: http://");
        Serial.println(WiFi.localIP());
    }

    if (settingsStarted) {
        sett.tick();
    }
}
#endif

void connectWiFi() {
    if (cWifiSsid[0] == '\0') {
        Serial.println("WiFi credentials are not configured");
        Serial.println("Create src/mywifipass.hpp from src/mywifipass_example.hpp");
        return;
    }

    Serial.printf("Connecting to %s", cWifiSsid);
    WiFi.mode(WIFI_STA);
    WiFi.begin(cWifiSsid, cWifiPassword);

    static constexpr uint32_t kWifiTimeoutMs = 15000;
    const uint32_t wifiStartMs = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - wifiStartMs < kWifiTimeoutMs) {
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
#if (AMP_ENABLE_SETTINGS != 0)
    Serial.println("Initial settings are in wled_config.hpp");
    Serial.println("WLED IP can be changed at runtime from the web settings page");
#else
    Serial.println("Settings are hardcoded in wled_config.hpp");
#endif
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

#if (AMP_ENABLE_SETTINGS != 0)
    strncpy(wledTargetIpAddress, cWledTargetIpAddress, sizeof(wledTargetIpAddress) - 1);
#endif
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

#if (AMP_ENABLE_SETTINGS != 0)
    tickSettings();
#endif

    // The driver sends the current matrix by its own timer.
    wled.tick(matrix);
}
