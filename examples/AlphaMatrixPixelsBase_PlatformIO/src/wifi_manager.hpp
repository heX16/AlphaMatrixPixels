#pragma once

// WiFi + OTA helper.
// - On ESP8266/ESP32: WiFiManager config portal (non-blocking) + ArduinoOTA.
// - On other boards (e.g. Arduino Nano): compiles to no-op stubs.
//
// Configuration lives in `led_config.hpp`:
// - AMP_WIFI_SSID, AMP_WIFI_PASSWORD (optional seed; portal is the primary setup)
// - AMP_WIFI_AP_PREFIX
// - AMP_OTA_HOSTNAME, AMP_OTA_PASSWORD
// - AMP_ENABLE_WIFI_OTA (0/1)
// - AMP_DEBUG_SERIAL (0/1): Serial logs via AMP_LOGF
//
// The LED loop keeps running while the portal is open: call handleOTA() every loop.

#include <Arduino.h>
#include "amp_log.hpp"

#if defined(ESP8266) || defined(ESP32)
  #if defined(ESP8266)
    #include <ESP8266WiFi.h>
  #elif defined(ESP32)
    #include <WiFi.h>
  #endif
  #include <ArduinoOTA.h>
  #include <WiFiManager.h>
#endif

// Event-log helpers live in a separate file and are pulled in only for debug builds.
#if (defined(ESP8266) || defined(ESP32)) && defined(AMP_ENABLE_WIFI_OTA) && (AMP_ENABLE_WIFI_OTA != 0) && defined(AMP_DEBUG_SERIAL) && (AMP_DEBUG_SERIAL != 0)
  #include "wifi_manager_log.hpp"
#endif

#if (defined(ESP8266) || defined(ESP32)) && defined(AMP_ENABLE_WIFI_OTA) && (AMP_ENABLE_WIFI_OTA != 0)

#ifndef AMP_WIFI_AP_PREFIX
#define AMP_WIFI_AP_PREFIX "AlphaMatrix"
#endif

// Open the portal if STA is still down this long after boot.
static constexpr uint32_t kAmpWifiBootPortalTimeoutMs = 15000;
// Open the portal if STA stays down this long after a successful connection.
static constexpr uint32_t kAmpWifiLostPortalTimeoutMs = 60000;

class AmpWifiOtaController {
 public:
  void begin() {
    bootMs_ = millis();
    disconnectedSinceMs_ = 0;
    otaStarted_ = false;
    state_ = State::BootWait;

    configureManager_();

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    buildPortalApNameOnce_();
#if defined(AMP_DEBUG_SERIAL) && (AMP_DEBUG_SERIAL != 0)
    ampWifiLogSubscribeEvents();
#endif

    // Device hostname (DHCP name shown in the router).
    // Reuse AMP_OTA_HOSTNAME to keep configuration in one place.
    if (sizeof(AMP_OTA_HOSTNAME) > 1) {
      #if defined(ESP8266)
        WiFi.hostname(AMP_OTA_HOSTNAME);
      #elif defined(ESP32)
        WiFi.setHostname(AMP_OTA_HOSTNAME);
      #endif
    }

    AMP_LOGF("wifi: begin hostname=%s ap=%s\n", AMP_OTA_HOSTNAME, portalApName_);

    // Start STA without waiting so setup() can return and the matrix can draw.
    if (wm_.getWiFiIsSaved()) {
      AMP_LOGF("wifi: connecting with saved credentials\n");
      WiFi.begin();
    } else if (hasSeedSsid_()) {
      AMP_LOGF("wifi: connecting with seed ssid=%s\n", AMP_WIFI_SSID);
      WiFi.begin(AMP_WIFI_SSID, AMP_WIFI_PASSWORD);
    } else {
      AMP_LOGF("wifi: no saved network, opening portal\n");
      startPortal_();
      state_ = State::PortalActive;
    }

    // Configure OTA callbacks once. We'll call ArduinoOTA.begin() only after WiFi connects.
    ArduinoOTA.setHostname(AMP_OTA_HOSTNAME);

    if (sizeof(AMP_OTA_PASSWORD) > 1) {
      ArduinoOTA.setPassword(AMP_OTA_PASSWORD);
    }

    ArduinoOTA.onStart([]() {
      // Keep handlers lightweight to avoid timing issues.
      AMP_LOGF("ota: start\n");
    });
    ArduinoOTA.onEnd([]() {
      AMP_LOGF("ota: end\n");
    });
    ArduinoOTA.onProgress([](unsigned int /*progress*/, unsigned int /*total*/) {});
    ArduinoOTA.onError([](ota_error_t error) {
      AMP_LOGF("ota: error %s (%u)\n", otaErrorName_(error), static_cast<unsigned>(error));
    });
  }

  void tick() {
    const uint32_t now = millis();

    // Serve captive-portal HTTP/DNS without blocking the render loop.
    wm_.process();

    if (WiFi.status() == WL_CONNECTED) {
      onConnected_();
      ArduinoOTA.handle();
      yield();
      return;
    }

    onDisconnected_(now);
  }

 private:
  enum class State : uint8_t {
    BootWait,
    Connected,
    PortalActive,
    LostWait,
  };

  static bool hasSeedSsid_() {
    return sizeof(AMP_WIFI_SSID) > 1;
  }

  static const char* otaErrorName_(ota_error_t error) {
    switch (error) {
      case OTA_AUTH_ERROR:
        return "auth";
      case OTA_BEGIN_ERROR:
        return "begin";
      case OTA_CONNECT_ERROR:
        return "connect";
      case OTA_RECEIVE_ERROR:
        return "receive";
      case OTA_END_ERROR:
        return "end";
      default:
        return "unknown";
    }
  }

  void buildPortalApNameOnce_() {
    if (portalNameReady_) {
      return;
    }

    uint8_t mac[6] = {0, 0, 0, 0, 0, 0};
    WiFi.macAddress(mac);

    // Prefix + last 3 MAC bytes keeps the SSID unique and within 32 chars
    // for the default prefix.
    snprintf(
      portalApName_,
      sizeof(portalApName_),
      "%s-%02X%02X%02X",
      AMP_WIFI_AP_PREFIX,
      mac[3],
      mac[4],
      mac[5]
    );
    portalNameReady_ = true;
  }

  void startPortal_() {
    if (wm_.getConfigPortalActive()) {
      return;
    }
    buildPortalApNameOnce_();
    AMP_LOGF("wifi: start portal ap=%s\n", portalApName_);
    wm_.startConfigPortal(portalApName_);
  }

  void stopPortal_() {
    if (wm_.getConfigPortalActive()) {
      AMP_LOGF("wifi: stop portal\n");
      wm_.stopConfigPortal();
    }
  }

  void configureManager_() {
    wm_.setDebugOutput(false);
    wm_.setConfigPortalBlocking(false);
    wm_.setConnectTimeout(10);
    wm_.setSaveConnectTimeout(10);
    wm_.setWiFiAutoReconnect(true);

    // WiFiManager has no public setters for these scan options.
    // They are public fields in the current WiFiManager version; keep this in one place.

    // Non-blocking scan to avoid long stalls in the render loop when the portal page is opened.
    wm_._asyncScan = true;
    // Keep a preloaded scan result so the WiFi list page does not trigger a synchronous scan.
    wm_._preloadwifiscan = true;
    // Cache scan results (ms) to reduce scan frequency (scans can cause visible frame drops on ESP8266).
    wm_._scancachetime = 60000;

    if (sizeof(AMP_OTA_HOSTNAME) > 1) {
      wm_.setHostname(AMP_OTA_HOSTNAME);
    }

    if (hasSeedSsid_()) {
      wm_.preloadWiFi(AMP_WIFI_SSID, AMP_WIFI_PASSWORD);
    }
  }

  void ensureOtaStarted_() {
    if (otaStarted_) {
      return;
    }
    ArduinoOTA.begin();
    otaStarted_ = true;
    AMP_LOGF("ota: listening hostname=%s\n", AMP_OTA_HOSTNAME);
  }

  void onConnected_() {
    const bool justConnected = (state_ != State::Connected);
    state_ = State::Connected;
    disconnectedSinceMs_ = 0;

    stopPortal_();
    ensureOtaStarted_();

    if (justConnected) {
      AMP_LOGF(
        "wifi: connected ip=%s rssi=%d\n",
        WiFi.localIP().toString().c_str(),
        static_cast<int>(WiFi.RSSI())
      );
    }
  }

  void onDisconnected_(uint32_t now) {
    if (wm_.getConfigPortalActive()) {
      if (state_ != State::PortalActive) {
        AMP_LOGF("wifi: portal already active while STA is down\n");
      }
      state_ = State::PortalActive;
      return;
    }

    if (state_ == State::Connected) {
      state_ = State::LostWait;
      disconnectedSinceMs_ = now;
      AMP_LOGF("wifi: lost connection, waiting %lu ms before portal\n",
               static_cast<unsigned long>(kAmpWifiLostPortalTimeoutMs));
    }

    if (state_ == State::LostWait) {
      if ((now - disconnectedSinceMs_) >= kAmpWifiLostPortalTimeoutMs) {
        AMP_LOGF("wifi: lost-connection timeout, opening portal\n");
        startPortal_();
        state_ = State::PortalActive;
      }
      return;
    }

    // BootWait (never connected yet): open the portal after a short grace period.
    if (state_ == State::BootWait) {
      if ((now - bootMs_) >= kAmpWifiBootPortalTimeoutMs) {
        AMP_LOGF("wifi: boot timeout, opening portal\n");
        startPortal_();
        state_ = State::PortalActive;
      }
    }
  }

  WiFiManager wm_;
  char portalApName_[33] = {0};
  bool portalNameReady_ = false;

  bool otaStarted_ = false;
  uint32_t bootMs_ = 0;
  uint32_t disconnectedSinceMs_ = 0;
  State state_ = State::BootWait;
};

inline AmpWifiOtaController& ampWifiOta() {
  static AmpWifiOtaController controller;
  return controller;
}

#endif

inline void setupOTA() {
#if (defined(ESP8266) || defined(ESP32)) && defined(AMP_ENABLE_WIFI_OTA) && (AMP_ENABLE_WIFI_OTA != 0)
  ampWifiOta().begin();
#endif
}

inline void handleOTA() {
#if (defined(ESP8266) || defined(ESP32)) && defined(AMP_ENABLE_WIFI_OTA) && (AMP_ENABLE_WIFI_OTA != 0)
  ampWifiOta().tick();
#endif
}
