// The few places where the ESP8266 and ESP32 Arduino cores differ. Everything
// else in the firmware is shared between both chips.
#pragma once

#include <Arduino.h>
#include <stdint.h>

#if defined(ESP32)
#include <ESPmDNS.h>
#include <WiFi.h>
#include <esp_system.h>
#else
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#endif

namespace platform {

// Last three bytes of the WiFi MAC, the same value on both chips, so names and
// MQTT ids keep the form they always had.
inline uint32_t chipId() {
#if defined(ESP32)
  const uint64_t mac = ESP.getEfuseMac();  // byte 0 of the MAC is the lowest byte
  return (static_cast<uint32_t>((mac >> 24) & 0xFF) << 16) | (static_cast<uint32_t>((mac >> 32) & 0xFF) << 8) |
         static_cast<uint32_t>((mac >> 40) & 0xFF);
#else
  return ESP.getChipId();
#endif
}

inline const char* chipName() {
#if defined(ESP32)
  return "ESP32";
#else
  return "ESP8266";
#endif
}

inline const char* resetReason() {
#if defined(ESP32)
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "Power on";
    case ESP_RST_SW: return "Software restart";
    case ESP_RST_PANIC: return "Exception/panic";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "Watchdog";
    case ESP_RST_BROWNOUT: return "Brownout";
    case ESP_RST_DEEPSLEEP: return "Deep sleep wake";
    default: return "Other";
  }
#else
  static String s;
  s = ESP.getResetReason();
  return s.c_str();
#endif
}

// Keep the radio awake: modem sleep makes RSSI updates bursty.
inline void radioAlwaysOn() {
#if defined(ESP32)
  WiFi.setSleep(false);
#else
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#endif
}

inline void setHostName(const char* name) {
#if defined(ESP32)
  WiFi.setHostname(name);
#else
  WiFi.hostname(name);
#endif
}

// The ESP8266 reports a wrong password as its own status; the ESP32 core only
// says "connect failed", so the portal falls back to its generic message there.
inline bool wrongPassword(wl_status_t s) {
#if defined(ESP32)
  (void)s;
  return false;
#else
  return s == WL_WRONG_PASSWORD;
#endif
}

inline bool isOpenNetwork(uint8_t scanIndex) {
#if defined(ESP32)
  return WiFi.encryptionType(scanIndex) == WIFI_AUTH_OPEN;
#else
  return WiFi.encryptionType(scanIndex) == ENC_TYPE_NONE;
#endif
}

// mDNS needs a poll on the ESP8266 only.
inline void mdnsUpdate() {
#if !defined(ESP32)
  MDNS.update();
#endif
}

}  // namespace platform
