// Hardcoded network and LED-strip settings for the WLED UDP example.
#pragma once

#include <AlphaMatrixPixels.h>

// Matrix size. It must match the LED order of your WLED segment.
constexpr uint8_t cWidth = 16;
constexpr uint8_t cHeight = 16;

// WiFi access point credentials.
constexpr const char* cWifiSsid = "YOUR_WIFI_SSID";
constexpr const char* cWifiPassword = "YOUR_WIFI_PASSWORD";

// IPv4 address of the WLED controller.
constexpr const char* cWledIpAddress = "192.168.1.100";

// Default WLED realtime UDP port.
constexpr uint16_t cWledUdpPort = 21324;

constexpr amp::csMappingPattern cMappingPattern = amp::csMappingPattern::Serpentine;
