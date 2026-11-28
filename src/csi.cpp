#include "csi.h"

#if defined(ESP32)

#include <Arduino.h>
#include <esp_wifi.h>
#include <lwip/ip_addr.h>
#include <ping/ping_sock.h>
#include <string.h>

#include "ripple_csi.h"

namespace csi {

namespace {

portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;

uint8_t bssid[6] = {0};
bool haveBssid = false;

// Written by the WiFi task, read by loop(); guarded by `lock`.
float sumChange = 0;
uint8_t pairs = 0;
uint32_t frames = 0;

// Only touched by the callback.
float prev[ripple::csi::kMaxSubcarriers];
size_t prevN = 0;
uint8_t prevMode = 0xFF;
uint8_t prevRate = 0xFF;

bool started = false;

#ifndef RIPPLE_CSI_PING_MS
#define RIPPLE_CSI_PING_MS 20  // 50 frames per second
#endif
esp_ping_handle_t pinger = nullptr;
uint32_t pingTarget = 0;
volatile uint32_t pingOk = 0, pingTimeout = 0;

void onPingOk(esp_ping_handle_t, void*) { pingOk = pingOk + 1; }
void onPingTimeout(esp_ping_handle_t, void*) { pingTimeout = pingTimeout + 1; }

void onCsi(void*, wifi_csi_info_t* info) {
  if (!info || !info->buf) return;
  uint8_t want[6];
  portENTER_CRITICAL(&lock);
  memcpy(want, bssid, 6);
  const bool have = haveBssid;
  portEXIT_CRITICAL(&lock);
  if (!have || memcmp(info->mac, want, 6) != 0) return;

  float amp[ripple::csi::kMaxSubcarriers];
  const size_t n = ripple::csi::lltfAmplitudes(reinterpret_cast<const int8_t*>(info->buf),
                                               static_cast<size_t>(info->len), amp);
  if (n == 0) return;

  // Frames sent with different modulation have slightly different responses;
  // compare like with like only.
  const uint8_t mode = info->rx_ctrl.sig_mode;
  const uint8_t rate = info->rx_ctrl.rate;
  float change = -1;
  if (prevN == n && prevMode == mode && prevRate == rate) {
    change = ripple::csi::decorrelation(prev, amp, n);
  }
  memcpy(prev, amp, n * sizeof(float));
  prevN = n;
  prevMode = mode;
  prevRate = rate;

  portENTER_CRITICAL(&lock);
  frames++;
  if (change >= 0 && pairs < 255) {
    sumChange += change;
    pairs++;
  }
  portEXIT_CRITICAL(&lock);
}

}  // namespace

void begin() {
  if (started) return;
  wifi_csi_config_t cfg = {};
  cfg.lltf_en = true;            // legacy long training field: present in every OFDM frame
  cfg.htltf_en = false;
  cfg.stbc_htltf2_en = false;
  cfg.ltf_merge_en = true;
  cfg.channel_filter_en = false;  // keep each subcarrier independent
  cfg.manu_scale = false;
  cfg.shift = 0;
  if (esp_wifi_set_csi_config(&cfg) != ESP_OK) return;
  if (esp_wifi_set_csi_rx_cb(onCsi, nullptr) != ESP_OK) return;
  if (esp_wifi_set_csi(true) != ESP_OK) return;
  started = true;
}

void probe(uint32_t gatewayIp) {
  if (gatewayIp == 0 || gatewayIp == pingTarget) return;
  if (pinger) {
    esp_ping_stop(pinger);
    esp_ping_delete_session(pinger);
    pinger = nullptr;
  }
  esp_ping_config_t cfg = ESP_PING_DEFAULT_CONFIG();
  cfg.count = ESP_PING_COUNT_INFINITE;
  cfg.interval_ms = RIPPLE_CSI_PING_MS;
  cfg.timeout_ms = 1000;
  cfg.data_size = 8;
  cfg.task_stack_size = 3072;
  ip_addr_t target;
  IP_ADDR4(&target, gatewayIp & 0xFF, (gatewayIp >> 8) & 0xFF, (gatewayIp >> 16) & 0xFF,
           (gatewayIp >> 24) & 0xFF);
  cfg.target_addr = target;
  esp_ping_callbacks_t cbs = {};
  cbs.on_ping_success = onPingOk;
  cbs.on_ping_timeout = onPingTimeout;
  if (esp_ping_new_session(&cfg, &cbs, &pinger) != ESP_OK) {
    pinger = nullptr;
    return;
  }
  esp_ping_start(pinger);
  pingTarget = gatewayIp;
}

void setBssid(const uint8_t* b) {
  if (!b) return;
  portENTER_CRITICAL(&lock);
  memcpy(bssid, b, 6);
  haveBssid = true;
  portEXIT_CRITICAL(&lock);
}

Reading take() {
  Reading r;
  portENTER_CRITICAL(&lock);
  r.pairs = pairs;
  r.change = pairs ? sumChange / pairs : 0;
  r.frames = frames;
  r.pingOk = pingOk;
  r.pingTimeout = pingTimeout;
  sumChange = 0;
  pairs = 0;
  portEXIT_CRITICAL(&lock);
  return r;
}

}  // namespace csi

#else  // chips without CSI

namespace csi {
void begin() {}
void probe(uint32_t) {}
void setBssid(const uint8_t*) {}
Reading take() { return Reading(); }
}  // namespace csi

#endif
