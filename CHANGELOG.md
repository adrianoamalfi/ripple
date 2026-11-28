# Changelog

All notable changes to this project are documented here. The format is based on
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and versions follow
[Semantic Versioning](https://semver.org/). Versions below 1.0 may change behavior
between releases.

## [Unreleased]

## [0.2.0] - 2026-11-28

Second pre-release: the ESP32. Details, verification and known limits:
[release log](https://github.com/adrianoamalfi/ripple/blob/main/docs/release-log.md).

### Added

- ESP32 support (classic ESP32, 4 MB): new `esp32dev` build, released as a single
  image to flash at `0x0`, and a matching entry in the web installer. Tested on an
  ESP32-D0WD-V3.
- CSI sensing on the ESP32: the board pings the router at 50 Hz and measures how much
  the channel response changes between frames, instead of the RSSI. It falls back to
  RSSI if no CSI arrives within 6 s of joining the WiFi. `/api/state` reports the
  signal in use (`sig`) and the CSI frame count (`csi`).
- The detector accepts any scalar signal (`Detector::updateSample`), and saved
  calibrations record which signal they belong to; one made on the other signal is
  ignored.
- Development builds with over-the-air updates for the ESP32 (`esp32dev_ota`, password
  in `include/secrets.h`); release images have no OTA.
- `-DRIPPLE_DIAG` prints loop timing, memory and CSI frame counters every 10 s.
- Unit tests for the CSI maths, float samples and the per-chip discovery messages
  (48 native tests, up from 38).

### Changed

- The dashboard shows "WiFi link" for the RSSI tile, names the signal in use
  ("Channel change (CSI)" or "Window variance, dB²"), lists the sensing mode in the
  device card, and no longer says a still person can never be detected.
- Home Assistant discovery follows the chip and the signal: model name, no dB² unit and
  a larger threshold range for CSI.
- Documentation, site and installer cover both chips.

### Fixed

- While the setup network was open, the board showed the WiFi setup page to everybody,
  even to people on the home WiFi with the board already online. Now only requests
  that arrive over the setup network get the setup page; the LAN gets the dashboard.
- A CSI threshold above 100 could not be set over MQTT (the limit was 100 for every
  signal).
- The router BSSID used to filter CSI frames could be read while it was being updated.
- ESP32: the fallback page is served without the deprecated `send_P`, and a fresh
  flash no longer logs errors for configuration files that do not exist yet.

### Known limitations

- On the ESP32 the guided calibration in a first real room gave "Fair": walking was
  seen in about a third of the seconds and a person sitting still was not detected.
  The CSI signal is a first version; better detection is planned.
- No dashboard password and no signed over-the-air updates for release builds yet.
- The quick calibration assumes an empty room; the guided one does not.
- A development OTA upload sometimes needs a second attempt.
- The ESP32-S2, S3 and C3 families are not supported.

## [0.1.0] - 2026-11-09

First public pre-release.

### Added

- Motion and presence detection from the RSSI of the link to the router: a 2-second
  sliding-window variance against a calibrated threshold, with hysteresis and a
  30-second presence hold.
- A guided calibration (empty room, walking, sitting still, empty room again) that
  derives the threshold from the room's own data and reports a quality verdict.
  Quick calibration and a manual threshold are available too. Calibration is saved in
  flash.
- A web dashboard served by the board: live signal chart, status, calibration,
  sensitivity, MQTT settings and device info. Light and dark themes, works on a
  phone. It has a built-in demo mode with a simulated board.
- MQTT with Home Assistant discovery: motion, presence, signal strength, signal
  fluctuation, a motion threshold you can change and a calibration button, with
  availability and Last Will.
- WiFi setup through a captive portal (`Ripple-xxxxxx`), a `ripple-xxxxxx.local` name,
  and a way to forget the saved network.
- REST and WebSocket interfaces, serial commands, and a project website with a live
  demo and a web installer.
- Unit tests for the algorithm, the calibration, the Home Assistant messages and the
  WiFi helpers, and continuous integration.

### Known limitations

- No dashboard password and no signed over-the-air updates yet. Update over USB.
- The presence timeout is fixed at 30 seconds.
- A person sitting perfectly still cannot be detected with the RSSI alone.

[Unreleased]: https://github.com/adrianoamalfi/ripple/compare/v0.2.0...HEAD
[0.2.0]: https://github.com/adrianoamalfi/ripple/releases/tag/v0.2.0
[0.1.0]: https://github.com/adrianoamalfi/ripple/releases/tag/v0.1.0
