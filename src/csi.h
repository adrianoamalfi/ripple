// CSI capture (ESP32 only). The WiFi driver hands us the channel response of
// every frame it receives; we keep the ones sent by the router we are joined
// to and turn consecutive pairs into one "how much did the room change" number.
#pragma once

#include <stdint.h>

namespace csi {

// True on chips that can capture CSI.
constexpr bool kSupported =
#if defined(ESP32)
    true;
#else
    false;
#endif

// Starts capturing (call once the WiFi is up; harmless to call again).
void begin();

// Pings the router at a steady rate: every reply is a frame we can read the
// channel from. The UDP probe the RSSI path uses is answered only a few times
// a second (routers rate-limit ICMP errors), which is too sparse for CSI.
// Safe to call every sample; it restarts the pings only if the target changes.
void probe(uint32_t gatewayIp);

// Follow this router (BSSID, 6 bytes); frames from other devices are ignored.
void setBssid(const uint8_t* bssid);

struct Reading {
  float change = 0;     // mean decorrelation (0..1) of the frame pairs since the last take()
  uint8_t pairs = 0;    // how many pairs it averages; 0 = no usable frame arrived
  uint32_t frames = 0;  // CSI frames from the router since boot
  uint32_t pingOk = 0;       // ping replies since boot
  uint32_t pingTimeout = 0;  // pings that got no reply
};

// Returns what arrived since the previous call and starts a new interval.
Reading take();

}  // namespace csi
