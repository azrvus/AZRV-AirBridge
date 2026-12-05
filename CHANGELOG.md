# Changelog

## Unreleased

- Initialize repository, MIT license, and staged development checklist.
- Identify connected original ESP32 via USB without writing flash.
- Add Arduino diagnostics for chip information and A2DP Source initialization.
- Compile diagnostics with installed ESP32 core 4.0.0 / ESP-IDF 6.1.1.
- Document hardware approval gate and A2DP dependency evaluation.

- Fix Arduino core 4 Classic memory retention and verify runtime Source initialization.
- Configure protected main, security features and pinned firmware CI.

- Begin Phase 2: pinned A2DP Source, exact-name discovery, safe NVS startup,
  persistent target, silent output and bounded test tone with host tests.
- Investigate silent playback with silence-only SBC/AVDTP/HCI instrumentation and
  independent FFmpeg decoding; add post-connection peer-acknowledged AVRCP volume.
- Fix multipoint preparation: persistent saved-peer retries, guarded connecting
  state, and explicit A2DP media start/suspension instead of continuous idle silence.

- Validate Phase 2 on hardware: earbud power-cycle recovery, persistent automatic
  reconnect, iPhone multipoint, bidirectional audio switching and ESP32 USB power-cycle
  recovery while iPhone audio continues; all passed without re-pairing.
