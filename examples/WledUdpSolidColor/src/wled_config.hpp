// Hardcoded network and LED-strip settings for the WLED UDP example.
#pragma once

#include <AlphaMatrixPixels.h>

// Matrix size. It must match the LED order of your WLED segment.
constexpr uint8_t cWidth = 16;
constexpr uint8_t cHeight = 16;

// WiFi access point credentials.
constexpr const char* cWifiSsid = "YOUR_WIFI_SSID";
constexpr const char* cWifiPassword = "YOUR_WIFI_PASSWORD";

// Initial target IPv4 address of the WLED controller.
// With AMP_ENABLE_SETTINGS this value only pre-fills the web settings input;
// an address entered in the web UI is applied for the current run only.
constexpr const char* cWledTargetIpAddress = "192.168.1.100";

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
