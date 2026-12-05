# AZRV AirBridge progress

## Phase 1 — complete

- [x] Inspect GitHub, Arduino CLI 1.6.0 and ESP32 core 4.0.0 / IDF 6.1.1.
- [x] Identify ESP32-D0WD-V3 revision 3.1, 4 MiB flash, Classic Bluetooth.
- [x] Compile, flash without full erase and verify A2DP Source initialization.
- [x] Merge protected PR #1 using a merge commit.

## Phase 2 — hardware acceptance complete

- [x] Implement pinned ESP32-A2DP Source and exact-name selection with persistent pairing.
- [x] Confirm audible two-second 440 Hz playback with 100 ms fades, PCM cap 5%, peer volume 32/127.
- [x] Independently validate SBC encoding and silent AVDTP/HCI delivery.
- [x] Fix post-connect AVRCP synchronization and distinguish peer acknowledgment from local volume.
- [x] Observe earbud case-close disconnection and automatic reconnect after removal, without pairing mode.
- [x] Fix persistent saved-peer recovery and false connected-state inference from failed readiness ACKs.
- [x] Keep idle media suspended; explicitly resume for audio and suspend afterward without dropping Bluetooth.
- [x] User confirms iPhone playback while ESP32 retains its idle connection for 50 seconds.
- [x] User USB power-cycles ESP32 while iPhone music continues; ESP32 automatically reconnects with saved pairing.
- [x] Confirm post-power-cycle peer volume32, idle media, zero PCM frames and stable connection through uptime75s.
- [x] User pauses iPhone; ESP32 resumes, plays the authorized 5% tone audibly, then automatically suspends.
- [x] User confirms iPhone audio resumes after the ESP32 tone.
- [x] Complete final ESP32 retention observation while iPhone audio resumed.
- [x] Run bounded-tone host tests and compile application/diagnostic sketches.

Phase 2 merged through protected [PR #2](https://github.com/azrvus/AZRV-AirBridge/pull/2)
with a merge commit after all required CI checks passed.

The observed silent-playback issue is resolved in the tested configuration. The
AVRCP control-path fix is the likely cause; it was not a fully isolated receiver
A/B experiment. The initial multipoint attempt failed and led to recovery/media
lifecycle fixes before the successful subsequent checks. See docs/phase2-results.md
and docs/audio-investigation.md for measurements and limits.

## Phase 3 — in development

- [x] Create feat/network-audio-streaming after Phase 2 merges.
- [x] Define authenticated packet layout and session-key derivation; host parser/authentication tests pass.
- [ ] Implement Station Mode provisioning and existing-router reconnection, with no hotspot.
- [ ] Implement authenticated local UDP PCM, session replay protection and bounded buffering.
- [ ] Add a minimal generated-tone / WAV sender and manual-IP/mDNS hostname discovery.
- [ ] Compile, test protocol handling and verify simultaneous Wi-Fi/Bluetooth on hardware.
- [ ] Measure actual loss, underruns, heap and stability; latency remains unmeasured until a physical measurement.

## Later phases — not implemented

- [ ] macOS live system-audio capture and selectable virtual output.
- [ ] ARM64 Linux PipeWire output and systemd service.
- [ ] Production provisioning/storage, installation, startup and performance polish.

No radio coexistence, network streaming, live desktop capture or latency success is
claimed yet. Development firmware uploads are approved; full flash erase and unrelated
system-wide changes still require explicit approval. No actual credentials, personal
device identifiers or raw serial logs belong in Git.
