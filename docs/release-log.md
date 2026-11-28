# Release log

What changed in each version, how it was verified and what is still rough. The
changelog ([CHANGELOG.md](../CHANGELOG.md)) is the terse list; this is the story.
Newest first.

## 0.2.0 (2026-11-28)

**ESP32 support, with channel-state sensing.**

### Highlights

- **Ripple now runs on the classic ESP32.** The same firmware, dashboard, calibration
  and Home Assistant integration; a new `esp32dev` build, a single image for the web
  installer (written at `0x0`), CI for it, and an entry in the installer's board list.
- **CSI instead of RSSI on the ESP32.** The ESP8266 can only read one whole-number
  signal strength per frame. The ESP32 can read the amplitude of every OFDM
  subcarrier. Ripple pings your router 50 times a second, takes the channel response
  of each reply, and uses how much its *shape* changed between consecutive frames as
  the signal (see [how it works](architecture.md#the-sensing-pipeline)). The shape-based
  measure ignores gain changes, so the radio adjusting its amplifier doesn't look like
  movement. If no CSI frames show up within 6 s of joining the WiFi, the board uses
  RSSI like an ESP8266.
- **Development over WiFi.** A separate `esp32dev_ota` build accepts firmware over the
  network, protected by a password in the git-ignored `include/secrets.h`. Release
  images have no update port.
- **A more honest dashboard and Home Assistant.** The dashboard says which signal it
  measures and stops claiming a still person is undetectable (with CSI that is for the
  guided calibration to say). Home Assistant gets the right model name, no wrong dB²
  unit and a threshold range that fits CSI.

### Verification

| What | Result |
|---|---|
| Hardware | ESP32-D0WD-V3 (rev 3.1), 4 MB flash, CP2102 USB bridge |
| Native unit tests | 48 pass (38 before) |
| Dashboard | 38 tests, type check and lint pass; embedded asset matches a fresh build; 239 KB gzip of a 300 KB budget |
| Builds | `esp32dev`, `nodemcuv2`, `d1_mini`, `esp12e` all compile; the ESP8266 builds are unchanged in behaviour |
| CI on `main` | Firmware tests, four board builds and dashboard checks green |
| Release image | The merged ESP32 image is byte-identical, at each offset, to the bootloader, partition table, boot_app0 and app that were flashed and run on the board |
| CSI stream | About 50 to 60 frames a second at the router; roughly 9 % of the 100 ms samples had no usable frame (probably replies sent at a rate that carries no usable channel data; not confirmed) and are skipped |
| Sampling | No sample more than 4 ms late over about 5 minutes |
| Memory | 138 KB free at the lowest point, no resets |
| Web server | 4 parallel clients, 1370 requests to `/api/state`, no failures |
| MQTT | Discovery, retained states, Last Will and the threshold command checked against a local `mosquitto` |
| WiFi setup network | The setup network opens and scans for networks on the ESP32 while CSI keeps flowing |
| OTA | Firmware and dashboard updated over WiFi several times |

### Upgrade notes

- **ESP32 only for now:** classic ESP32 (4 MB). S2, S3 and C3 are not supported yet.
- **Calibrate again.** A saved calibration records which signal it was learned on;
  one made on RSSI is ignored by a board that measures CSI, and the other way round.
  ESP8266 users are unaffected.
- **Home Assistant** republishes its retained discovery messages when the board
  connects; the entities keep their ids. The fluctuation sensor of an ESP32 loses its
  dB² unit.
- **Switching a board between `esp32dev` and `esp32dev_ota`** changes the partition
  table and erases its saved settings.

### Known limitations

- **CSI is a first version and the first field result is only "Fair".** In the first
  real room the guided calibration saw walking
  in about 36 % of the seconds, did not detect a person sitting still, and had no
  false alarms in the empty-room check. The signal reacts to movement and is quiet
  when the room is empty, but the way the detector uses it is the first attempt and
  is the next thing to improve. Run the guided calibration where the board will live
  and open a field report with the verdict.
- **The quick calibration is fragile.** It assumes an empty room for 45 seconds; someone
  walking by raises the threshold. The guided calibration does not have this problem
  and is the one that is saved.
- **Development OTA is occasionally flaky:** the first attempt sometimes ends with "No
  Answer to our Authentication"; run it again.
- **A wrong WiFi password on the ESP32** shows the generic "Could not connect"
  message; the ESP32 core doesn't report that case separately.
- **The setup page on a phone** was checked through the network scan only on the
  ESP32, not with a phone joined to the setup network.
- The 9 % of samples without a CSI pair are skipped, not interpolated; a long gap
  stretches the 2-second window.

## 0.1.0 (2026-11-09)

First public pre-release: RSSI-based motion and presence detection on the ESP8266
(NodeMCU, D1 mini, ESP-12E/F), the guided calibration, a dashboard served by the
board, a WiFi setup portal, MQTT with Home Assistant discovery, a web installer and a
live demo. See the [changelog](../CHANGELOG.md#010---2026-11-09).
