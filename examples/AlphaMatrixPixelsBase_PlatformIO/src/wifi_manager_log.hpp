#pragma once

// WiFi stack event logs for wifi_manager.hpp.
// Included and called only when AMP_DEBUG_SERIAL is enabled.

#include <Arduino.h>
#include <cstring>
#include "amp_log.hpp"

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
#elif defined(ESP32)
  #include <WiFi.h>
#endif

inline void ampWifiLogFormatMac_(char* dst, size_t dstSize, const uint8_t* mac) {
  snprintf(
    dst,
    dstSize,
    "%02X:%02X:%02X:%02X:%02X:%02X",
    mac[0],
    mac[1],
    mac[2],
    mac[3],
    mac[4],
    mac[5]
  );
}

#if defined(ESP32)
inline void ampWifiLogOnEsp32Event_(arduino_event_id_t event, arduino_event_info_t info) {
  char mac[18] = {0};
  char ssid[33] = {0};

  switch (event) {
    case ARDUINO_EVENT_WIFI_STA_START:
      AMP_LOGF("wifi event: sta start\n");
      break;
    case ARDUINO_EVENT_WIFI_STA_CONNECTED: {
      const uint8_t ssidLen = info.wifi_sta_connected.ssid_len;
      const uint8_t copyLen = (ssidLen < sizeof(ssid) - 1) ? ssidLen : static_cast<uint8_t>(sizeof(ssid) - 1);
      memcpy(ssid, info.wifi_sta_connected.ssid, copyLen);
      AMP_LOGF(
        "wifi event: sta connected ssid=%s ch=%u\n",
        ssid,
        static_cast<unsigned>(info.wifi_sta_connected.channel)
      );
      break;
    }
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: {
      const uint8_t ssidLen = info.wifi_sta_disconnected.ssid_len;
      const uint8_t copyLen = (ssidLen < sizeof(ssid) - 1) ? ssidLen : static_cast<uint8_t>(sizeof(ssid) - 1);
      memcpy(ssid, info.wifi_sta_disconnected.ssid, copyLen);
      AMP_LOGF(
        "wifi event: sta disconnected ssid=%s reason=%u rssi=%d\n",
        ssid,
        static_cast<unsigned>(info.wifi_sta_disconnected.reason),
        static_cast<int>(info.wifi_sta_disconnected.rssi)
      );
      break;
    }
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      AMP_LOGF("wifi event: sta got ip %s\n", WiFi.localIP().toString().c_str());
      break;
    case ARDUINO_EVENT_WIFI_STA_LOST_IP:
      AMP_LOGF("wifi event: sta lost ip\n");
      break;
    case ARDUINO_EVENT_WIFI_AP_START:
      AMP_LOGF("wifi event: ap start\n");
      break;
    case ARDUINO_EVENT_WIFI_AP_STOP:
      AMP_LOGF("wifi event: ap stop\n");
      break;
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
      ampWifiLogFormatMac_(mac, sizeof(mac), info.wifi_ap_staconnected.mac);
      AMP_LOGF(
        "wifi event: ap client join mac=%s aid=%u\n",
        mac,
        static_cast<unsigned>(info.wifi_ap_staconnected.aid)
      );
      break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
      ampWifiLogFormatMac_(mac, sizeof(mac), info.wifi_ap_stadisconnected.mac);
      AMP_LOGF(
        "wifi event: ap client leave mac=%s aid=%u\n",
        mac,
        static_cast<unsigned>(info.wifi_ap_stadisconnected.aid)
      );
      break;
    default:
      break;
  }
}
#endif

inline void ampWifiLogSubscribeEvents() {
#if defined(ESP8266)
  // ESP8266 unsubscribes when the last WiFiEventHandler copy is destroyed.
  static WiFiEventHandler staConnectedHandler;
  static WiFiEventHandler staDisconnectedHandler;
  static WiFiEventHandler staGotIpHandler;
  static WiFiEventHandler staDhcpTimeoutHandler;
  static WiFiEventHandler apStaConnectedHandler;
  static WiFiEventHandler apStaDisconnectedHandler;

  staConnectedHandler = WiFi.onStationModeConnected(
    [](const WiFiEventStationModeConnected& event) {
      AMP_LOGF(
        "wifi event: sta connected ssid=%s ch=%u\n",
        event.ssid.c_str(),
        static_cast<unsigned>(event.channel)
      );
    }
  );
  staDisconnectedHandler = WiFi.onStationModeDisconnected(
    [](const WiFiEventStationModeDisconnected& event) {
      AMP_LOGF(
        "wifi event: sta disconnected ssid=%s reason=%u\n",
        event.ssid.c_str(),
        static_cast<unsigned>(event.reason)
      );
    }
  );
  staGotIpHandler = WiFi.onStationModeGotIP(
    [](const WiFiEventStationModeGotIP& event) {
      AMP_LOGF("wifi event: sta got ip %s\n", event.ip.toString().c_str());
    }
  );
  staDhcpTimeoutHandler = WiFi.onStationModeDHCPTimeout(
    []() {
      AMP_LOGF("wifi event: sta dhcp timeout\n");
    }
  );
  apStaConnectedHandler = WiFi.onSoftAPModeStationConnected(
    [](const WiFiEventSoftAPModeStationConnected& event) {
      char mac[18] = {0};
      ampWifiLogFormatMac_(mac, sizeof(mac), event.mac);
      AMP_LOGF("wifi event: ap client join mac=%s aid=%u\n", mac, static_cast<unsigned>(event.aid));
    }
  );
  apStaDisconnectedHandler = WiFi.onSoftAPModeStationDisconnected(
    [](const WiFiEventSoftAPModeStationDisconnected& event) {
      char mac[18] = {0};
      ampWifiLogFormatMac_(mac, sizeof(mac), event.mac);
      AMP_LOGF("wifi event: ap client leave mac=%s aid=%u\n", mac, static_cast<unsigned>(event.aid));
    }
  );
#elif defined(ESP32)
  WiFi.onEvent(&ampWifiLogOnEsp32Event_);
#endif
}
