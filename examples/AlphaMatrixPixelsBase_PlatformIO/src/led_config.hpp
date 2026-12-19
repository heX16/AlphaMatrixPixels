// LED configuration presets for AlphaMatrixPixels Arduino sketch.
// All comments in English (project convention).
#pragma once

#include <stdint.h>
#include <FastLED.h>

// Output gamma correction (applied to FastLED output buffer right before show()).
// Set AMP_ENABLE_GAMMA to 0 to disable.
#define AMP_ENABLE_GAMMA 1

// FastLED color correction (channel scaling), e.g. TypicalLEDStrip.
// This is NOT gamma correction; it can be enabled together with gamma.
#define AMP_ENABLE_COLOR_CORRECTION 1

// Color correction type
#define AMP_COLOR_CORRECTION TypicalLEDStrip


// Select a preset by number:
//   #define LED_CFG 3
//
// Each preset defines:
// - LED_CHIPSET (FastLED chipset selector for addLeds templates)
// - cDataPin / cClockPin (if required)
// - cLedRgbOrder (channel order)
// - LED_INIT_MODE (which FastLED.addLeds overload to use)
//
// Notes:
// - LED_INIT_MODE = 1: LED_TYPE + DATA_PIN + CLOCK_PIN + LED_RGB_TYPE
// - LED_INIT_MODE = 2: LED_TYPE + DATA_PIN + LED_RGB_TYPE
// - LED_INIT_MODE = 3: LED_TYPE + LED_RGB_TYPE

// If you prefer to keep this file untouched, override LED_CFG in your sketch
// BEFORE including this header.
#ifndef LED_CFG
  #if defined(CONFIG_IDF_TARGET_ESP32S2) || defined(ARDUINO_ESP32S2_DEV)
    #define LED_CFG 8
  #elif defined(ESP32)
    #define LED_CFG 7
  #else
    #define LED_CFG 6
  #endif
#endif

#if (LED_CFG == 1)
// Preset name: "елка"
#define LED_CHIPSET LPD6803
constexpr uint8_t cDataPin = 11;
constexpr uint8_t cClockPin = 13;
constexpr EOrder cLedRgbOrder = RGB;
#define LED_INIT_MODE 1

#elif (LED_CFG == 2)
// Preset name: "матрица на окне", controller: Arduino Nano
#define LED_CHIPSET SM16716
constexpr uint8_t cDataPin = 11;
constexpr uint8_t cClockPin = 13;
constexpr EOrder cLedRgbOrder = RGB;
#define LED_INIT_MODE 1

#elif (LED_CFG == 3)
// Preset name: "лента у брата"
#define LED_CHIPSET WS2812
constexpr uint8_t cDataPin = 6;
constexpr EOrder cLedRgbOrder = GRB;
#define LED_INIT_MODE 2

#elif (LED_CFG == 4)
// Preset name: "еще одна гирляна"
#define LED_CHIPSET LPD6803
constexpr uint8_t cDataPin = D1;
constexpr uint8_t cClockPin = D2;
constexpr EOrder cLedRgbOrder = RGB;
#define LED_INIT_MODE 1

#elif (LED_CFG == 5)
// Preset name: "часы"
#define LED_CHIPSET APA102
constexpr uint8_t cDataPin = 11;
constexpr uint8_t cClockPin = 13;
constexpr EOrder cLedRgbOrder = BRG;
#define LED_INIT_MODE 1

#elif (LED_CFG == 6)
// Preset name: "матрица на окне", controller: ESP8266 (NodeMCU v3)
#define LED_CHIPSET SM16716
constexpr EOrder cLedRgbOrder = RGB;
// #define LED_INIT_MODE 3 - fail
#define LED_INIT_MODE 1
constexpr uint8_t cDataPin = 5;    // D1 GPIO_05
constexpr uint8_t cClockPin = 4;   // D2 GPIO_04
// constexpr uint8_t cDataPin = 13;    // GPIO13 (SPI MOSI)
// constexpr uint8_t cClockPin = 14;   // GPIO14 (SPI SCLK)
// Matrix size for this configuration
constexpr uint8_t cWidth = 8;
constexpr uint8_t cHeight = 7;
#define AMP_MATRIX_SIZE_DEFINED

#elif (LED_CFG == 7)
// Preset name: "матрица на окне", controller: ESP32 DevKit
// Same SM16716 8x7 matrix as LED_CFG 6. Pins are ESP32 VSPI MOSI/SCLK.
#define LED_CHIPSET SM16716
constexpr EOrder cLedRgbOrder = RGB;
#define LED_INIT_MODE 1
constexpr uint8_t cDataPin = 23;   // GPIO 23 (VSPI MOSI)
constexpr uint8_t cClockPin = 18;  // GPIO 18 (VSPI SCLK)
constexpr uint8_t cWidth = 8;
constexpr uint8_t cHeight = 7;
#define AMP_MATRIX_SIZE_DEFINED

#elif (LED_CFG == 8)
// Preset name: "матрица на окне", controller: ESP32-S2
// Same SM16716 8x7 matrix as LED_CFG 6/7.
// ESP32-S2 has no GPIO 22-25, so classic ESP32 VSPI pins cannot be used.
// GPIO 19/20 are native USB D-/D+ and must stay free for USB CDC.
// GPIO 18 is the Saola-1 RGB LED. GPIO 26-32 are flash/PSRAM.
// Use the default ESP32-S2 Arduino SPI pins, broken out on Saola-1 J3.
#define LED_CHIPSET SM16716
constexpr EOrder cLedRgbOrder = RGB;
#define LED_INIT_MODE 1
constexpr uint8_t cDataPin = 35;   // GPIO 35 (FSPI MOSI)
constexpr uint8_t cClockPin = 36;  // GPIO 36 (FSPI SCK)
constexpr uint8_t cWidth = 8;
constexpr uint8_t cHeight = 7;
#define AMP_MATRIX_SIZE_DEFINED

#else
#error "LED_CFG invalid config number"
#endif


// ---------------------------
// Matrix size configuration
// ---------------------------
// Default matrix size (used if not defined in LED_CFG preset above)
#ifndef AMP_MATRIX_SIZE_DEFINED
constexpr uint8_t cWidth = 8;
constexpr uint8_t cHeight = 8;
#endif


// ---------------------------
// WiFi + OTA configuration
// ---------------------------
//
// This section is intentionally board-agnostic (no ESP headers here),
// so the project can still compile for boards without WiFi (e.g. Arduino Nano).
//
// To enable WiFi/OTA on ESP8266/ESP32:
// - Leave AMP_ENABLE_WIFI_OTA = 1
// - Configure the home network from a phone via the WiFiManager portal
// - Optionally seed AMP_WIFI_SSID / AMP_WIFI_PASSWORD for the first connection
// - Optionally set AMP_OTA_HOSTNAME / AMP_OTA_PASSWORD / AMP_WIFI_AP_PREFIX
//
// The implementation is in `wifi_manager.hpp`.
#define AMP_ENABLE_WIFI_OTA 1

// Optional WiFi seed credentials (ESP8266/ESP32 only).
//
// Primary setup is the WiFiManager portal (AP name: AMP_WIFI_AP_PREFIX + MAC suffix).
// If these macros are empty, the device opens the portal when no network is saved.
// If they are set, firmware tries them once when flash has no saved WiFiManager network.
//
// Provide optional seed credentials via one of the following:
// - Create `src/mywifipass.hpp` (gitignored) with AMP_WIFI_SSID / AMP_WIFI_PASSWORD
// - Define AMP_WIFI_SSID / AMP_WIFI_PASSWORD via `build_flags` in `platformio.ini`
#if !defined(AMP_WIFI_SSID) || !defined(AMP_WIFI_PASSWORD)
  #if defined(__has_include)
    #if __has_include("mywifipass.hpp")
      #include "mywifipass.hpp"
    #endif
  #endif
#endif

#ifndef AMP_WIFI_SSID
  #define AMP_WIFI_SSID ""
#endif

#ifndef AMP_WIFI_PASSWORD
  #define AMP_WIFI_PASSWORD ""
#endif

// SoftAP name prefix. Firmware appends '-' and the last 3 MAC bytes,
// e.g. AlphaMatrix-A1B2C3, so nearby devices do not share the same SSID.
#ifndef AMP_WIFI_AP_PREFIX
#define AMP_WIFI_AP_PREFIX "AlphaMatrix"
#endif

// OTA settings (ESP8266/ESP32 only).
#ifndef AMP_OTA_HOSTNAME
#define AMP_OTA_HOSTNAME "alphamatrix"
#endif

// Note: AMP_OTA_HOSTNAME is also used as the WiFi device hostname (DHCP name in your router).

// Leave empty for no OTA password (not recommended on shared networks).
#ifndef AMP_OTA_PASSWORD
#define AMP_OTA_PASSWORD ""
#endif


// ---------------------------
// GyverSettings (web UI)
// ---------------------------
//
// SettingsESP is compiled only on ESP8266/ESP32. Set AMP_ENABLE_SETTINGS to 0
// to skip the web settings page.
// On boards without ESP8266/ESP32 the flag is forced to 0.
//
// The page is served after WiFi STA connects, so keep AMP_ENABLE_WIFI_OTA = 1
// when Settings is enabled. Implementation is in AlphaMatrixPixelsBase.ino.
#ifndef AMP_ENABLE_SETTINGS
#define AMP_ENABLE_SETTINGS 1
#endif

#if !defined(ESP8266) && !defined(ESP32)
#undef AMP_ENABLE_SETTINGS
#define AMP_ENABLE_SETTINGS 0
#endif

// Serial debug prints. Enabled by PlatformIO env esp32s2-debug-serial.
#ifndef AMP_DEBUG_SERIAL
#define AMP_DEBUG_SERIAL 0
#endif

