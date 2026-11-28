// Over-the-air updates for development builds (ESP32, -DRIPPLE_OTA).
//
// Off in release builds: an update port on the LAN is only acceptable with a
// password, and that password lives in include/secrets.h, which release builds
// do not have.
#pragma once

#include <stdint.h>

namespace ota {

// Call from loop(). Starts listening once the WiFi is up; does nothing when the
// build has no OTA.
void loop(bool wifiUp, const char* hostName);

}  // namespace ota
