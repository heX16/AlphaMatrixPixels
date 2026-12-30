#pragma once

#include <stdint.h>
#include "matrix_pixels.hpp"
#include "color_rgba.hpp"
#include "gamma8_lut.hpp"
#include "driver_base.hpp"

// Enable gamma correction by default if AMP_ENABLE_GAMMA is not defined.
#ifndef AMP_ENABLE_GAMMA
#define AMP_ENABLE_GAMMA 1
#endif

// WLED UDP output is available on ESP8266/ESP32 Arduino cores.
#if defined(ARDUINO) && (defined(ESP8266) || defined(ESP32) || defined(ARDUINO_ARCH_ESP8266) || defined(ARDUINO_ARCH_ESP32))

#include <Arduino.h>
#include <WiFiUdp.h>
#include <small_timer.hpp>

namespace amp {

using ::uint8_t;
using ::uint16_t;

// Drive a WLED controller over UDP realtime protocol (IPv4, DNRGB).
// Call tick() from loop(); packets are sent only when the small_timer fires.
class csWledUdpDriver {
public:
    static constexpr uint8_t kProtocolDnrgb = 0x04;
    static constexpr uint16_t kMaxLedsPerPacket = 489;
    static constexpr uint16_t kDefaultPort = 21324;
    static constexpr uint8_t kDefaultTimeoutSec = 30;
    // Default send rate: 60 FPS. Integer division: 1000 ms / 60 = 16 ms.
    static constexpr uint16_t kDefaultSendIntervalMs = 1000u / 60u;

    IPAddress ip;
    uint16_t port = kDefaultPort;
    uint8_t timeout = kDefaultTimeoutSec;
    uint16_t sendIntervalMs = kDefaultSendIntervalMs;
    csMappingPattern mapping = csMappingPattern::Serpentine;

    explicit csWledUdpDriver(IPAddress ipAddress)
        : ip(ipAddress) {}

    explicit csWledUdpDriver(const char* ipString)
        : ip() {
        set_ip_from_string(ipString);
    }

    virtual ~csWledUdpDriver() = default;

    void set_ip(IPAddress ipAddress) noexcept {
        ip = ipAddress;
    }

    bool set_ip_from_string(const char* ipString) {
        return ip.fromString(ipString);
    }

    void set_port(uint16_t udpPort) noexcept {
        port = udpPort;
    }

    void set_timeout(uint8_t timeoutSeconds) noexcept {
        timeout = timeoutSeconds;
    }

    void set_send_interval_ms(uint16_t intervalMs) noexcept {
        sendIntervalMs = (intervalMs == 0) ? 1 : intervalMs;
    }

    void set_mapping(csMappingPattern pattern) noexcept {
        mapping = pattern;
    }

    // Poll the send timer and transmit the current matrix when it fires.
    // startOnce() starts the timer on the first call if it is stopped.
    void tick(const csMatrixPixels& matrix) {
        sendTimer_.startOnce(sendIntervalMs);

        if (sendTimer_.run()) {
            sendFrame(matrix);
            sendTimer_.start(sendIntervalMs);
        }
    }

    // Called when a DNRGB packet could not be started or finished.
    // Override this to count failures or log them. Default implementation does nothing.
    virtual void onPacketSendFailed(uint16_t startIndex) {
        (void)startIndex;
    }

private:
    WiFiUDP udp_;
    csTimer sendTimer_;

    // Begin a WLED DNRGB realtime packet and write its fixed header:
    // protocol, timeout, and the 16-bit start index (big-endian).
    // Returns false if the UDP packet could not be started.
    bool beginDnrgbPacket(uint16_t startIndex) {
        if (!udp_.beginPacket(ip, port)) {
            return false;
        }

        udp_.write(kProtocolDnrgb);
        udp_.write(timeout);
        udp_.write(static_cast<uint8_t>(startIndex >> 8));
        udp_.write(static_cast<uint8_t>(startIndex & 0xFFu));
        return true;
    }

    void writeMappedPixel(const csMatrixPixels& matrix, uint16_t index, uint8_t width, uint8_t height) {
        uint8_t x = 0;
        uint8_t y = 0;
        unmapLedIndex(index, width, height, mapping, x, y);

        const csColorRGBA c = matrix.getPixel(x, y);

        // Apply alpha as brightness, matching the FastLED driver.
        const uint8_t rScaled = mul8(c.r, c.a);
        const uint8_t gScaled = mul8(c.g, c.a);
        const uint8_t bScaled = mul8(c.b, c.a);

#if AMP_ENABLE_GAMMA
        udp_.write(amp_gamma_correct8(rScaled));
        udp_.write(amp_gamma_correct8(gScaled));
        udp_.write(amp_gamma_correct8(bScaled));
#else
        udp_.write(rScaled);
        udp_.write(gScaled);
        udp_.write(bScaled);
#endif
    }

    void sendFrame(const csMatrixPixels& matrix) {
        const tMatrixPixelsSize widthSize = matrix.width();
        const tMatrixPixelsSize heightSize = matrix.height();
        if (widthSize == 0 || heightSize == 0) {
            return;
        }

        const uint8_t width = static_cast<uint8_t>(widthSize);
        const uint8_t height = static_cast<uint8_t>(heightSize);
        const uint16_t numLeds = static_cast<uint16_t>(width) * static_cast<uint16_t>(height);

        // One DNRGB packet can carry at most 489 LEDs, so a longer strip is sent
        // as several packets. Each outer iteration builds one packet:
        // startIndex is the first LED of this chunk (0, 489, 978, ...).
        // The packet header is protocol, timeout, and this start index.
        for (uint16_t startIndex = 0; startIndex < numLeds; startIndex = static_cast<uint16_t>(startIndex + kMaxLedsPerPacket)) {
            uint16_t ledsInPacket = static_cast<uint16_t>(numLeds - startIndex);
            if (ledsInPacket > kMaxLedsPerPacket) {
                ledsInPacket = kMaxLedsPerPacket;
            }

            if (!beginDnrgbPacket(startIndex)) {
                onPacketSendFailed(startIndex);
                continue;
            }

            // Write RGB bytes for every LED in this packet, in strip order.
            // LED index startIndex+i is mapped back to matrix (x, y), then
            // alpha and optional gamma are applied before the three bytes go out.
            for (uint16_t i = 0; i < ledsInPacket; ++i) {
                writeMappedPixel(matrix, static_cast<uint16_t>(startIndex + i), width, height);
            }

            if (!udp_.endPacket()) {
                onPacketSendFailed(startIndex);
            }
        }
    }
};

} // namespace amp

#endif // ARDUINO ESP8266/ESP32
