# Progress

- [x] Inspect workspace and GitHub authentication.
- [x] Verify remote repository is empty.
- [x] Inspect installed Arduino tooling (CLI 1.6.0, ESP32 core 4.0.0).
- [x] Establish and push main.
- [x] Identify connected ESP32-D0WD-V3 revision 3.1 and Bluetooth Classic support.
- [x] Compile minimal hardware diagnostics (core 4.0.0 / IDF 6.1.1).
- [x] Obtain standing development-flash approval; verify runtime diagnostics.
- [ ] Phase 2: A2DP Source discovery, pairing, quiet tone, persistence, multipoint.
- [ ] Phase 3: station Wi-Fi and local audio transport.
- [ ] Phase 4: macOS audio integration.
- [ ] Phase 5: ARM64 PipeWire integration.
- [ ] Phase 6: security, performance measurement, installation, CI, documentation.

No physical playback, pairing, radio coexistence, or latency tests performed.

Corrected diagnostics: 1,068,233 bytes program, 41,888 bytes static RAM.
Physical runtime A2DP Source initialization passed; post-init heap 152,524 bytes,
minimum 150,564 bytes. See docs/phase1-results.md for evidence and limits.
ESP32-A2DP 1.8.12 compile probe passes; playback remains unverified.

## Phase 2 implementation

- [x] Create feat/bluetooth-a2dp after merging verified Phase 1 through protected PR #1.
- [x] Pin ESP32-A2DP revision in a project-local bootstrap script.
- [x] Implement exact-name discovery, SSP and saved-peer reconnect.
- [x] Implement silent default and bounded quiet tone; host signal tests pass.
- [x] Compile and flash Phase 2; verify serial idle and disconnected-command rejection.
- [ ] Pair headphones and verify quiet playback with user confirmation.
- [ ] Verify reset/reconnect, power-cycle recovery and iPhone multipoint.

Phase 2 board smoke test: idle heap 232,440 bytes, minimum 225,220 bytes;
no PCM frames generated. See docs/phase2-results.md. Waiting for exact headphone
name and pairing-mode confirmation before discovery and audio tests.

Instrumented 1% test: actual callback peak 326 before and after gain; 175,978
nonzero interleaved samples at each point. Negotiated SBC 44.1 kHz joint stereo,
audio started, reported volume 32/127. Waiting for user audibility confirmation;
no amplitude above 1% authorized. See docs/phase2-results.md.

Authorized 5% faded test sent once after approved firmware update and reconnect.
PCM peak 1637 before/after gain, 176,270 nonzero interleaved samples, volume32/127,
SBC 44.1 kHz joint stereo. Muted; waiting for user audibility confirmation.
No further amplitude increase authorized.
