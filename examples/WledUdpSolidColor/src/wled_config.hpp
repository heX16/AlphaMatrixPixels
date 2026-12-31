// Hardcoded network and LED-strip settings for the WLED UDP example.
#pragma once

#include <AlphaMatrixPixels.h>

// Matrix size. It must match the LED order of your WLED segment.
constexpr uint8_t cWidth = 16;
constexpr uint8_t cHeight = 16;

// WiFi access point credentials.
//
// Keep real credentials in src/mywifipass.hpp (gitignored). Create it from
// src/mywifipass_example.hpp. If the file or macros are missing, empty
// defaults are used and WiFi connection is skipped by the sketch.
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

constexpr const char* cWifiSsid = AMP_WIFI_SSID;
constexpr const char* cWifiPassword = AMP_WIFI_PASSWORD;

// Initial target IPv4 address of the WLED controller.
// With AMP_ENABLE_SETTINGS this value only pre-fills the web settings input;
// an address entered in the web UI is applied for the current run only.
constexpr const char* cWledTargetIpAddress = "192.168.3.25";

// Enough for "255.255.255.255" plus the terminating zero.
constexpr uint8_t cWledIpAddressSize = 16;

// GyverSettings (SettingsESP) web UI. Available only on ESP8266/ESP32.
#ifndef AMP_ENABLE_SETTINGS
#define AMP_ENABLE_SETTINGS 1
#endif

#if !defined(ESP8266) && !defined(ESP32)
#undef AMP_ENABLE_SETTINGS
#define AMP_ENABLE_SETTINGS 0
#endif

// Default WLED realtime UDP port.
constexpr uint16_t cWledUdpPort = 21324;

constexpr amp::csMappingPattern cMappingPattern = amp::csMappingPattern::Serpentine;
