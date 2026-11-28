#include "ota.h"

#if defined(RIPPLE_OTA) && defined(ESP32)

#include <ArduinoOTA.h>
#include <Arduino.h>

#if __has_include("secrets.h")
#include "secrets.h"
#endif
#ifndef RIPPLE_OTA_PASSWORD
#error "RIPPLE_OTA needs RIPPLE_OTA_PASSWORD in include/secrets.h"
#endif

namespace ota {

namespace {
bool started = false;
}

void loop(bool wifiUp, const char* hostName) {
  if (!started) {
    if (!wifiUp) return;
    ArduinoOTA.setHostname(hostName);
    ArduinoOTA.setPassword(RIPPLE_OTA_PASSWORD);
    ArduinoOTA.setMdnsEnabled(false);  // wifi_setup already announces the board
    ArduinoOTA.onStart([]() { Serial.println("OTA: update starting"); });
    ArduinoOTA.onEnd([]() { Serial.println("OTA: done, restarting"); });
    ArduinoOTA.onError([](ota_error_t e) { Serial.printf("OTA: error %u\n", static_cast<unsigned>(e)); });
    ArduinoOTA.begin();
    started = true;
    Serial.println("OTA: ready on port 3232");
  }
  ArduinoOTA.handle();
}

}  // namespace ota

#else

namespace ota {
void loop(bool, const char*) {}
}  // namespace ota

#endif
