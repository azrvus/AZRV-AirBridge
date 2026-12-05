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

Pairing and repeated silent reconnects are observed on hardware. Requested tone
commands produced nonzero PCM, but the user reports no audible media playback.
Radio coexistence and latency remain untested.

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
- [x] Pair headphones and observe connected/started media states.
- [x] Confirm audible media playback after the AVRCP synchronization fix (one authorized 5% faded tone).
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

## Silent-playback investigation

- [x] Stop audible tests and amplitude escalation after user reports no media audio.
- [x] Inspect pinned library and IDF source; compare official minimal source example.
- [x] Run silence-only standalone callback/SBC/AVDTP/HCI hardware trace.
- [x] Independently decode radio-bound SBC silence and offline nonzero encoder output.
- [x] Separate local volume from peer AVRCP acknowledgment; implement post-connect synchronization.
- [x] Enable passive AVRCP media-key observation (target was previously opt-in/disabled).
- [x] Verify corrected application silently reconnects, peer volume acknowledges 32, media starts, PCM stays zero.
- [ ] Receiver-side physical baseline with properly worn earbuds and known iPhone audio.

No source encoding/transport defect found in non-audible checks. Unsynchronized
initial volume is a confirmed control-path gap and a plausible cause; sole playback
root cause remains unproven. Wear detection is not confirmed in primary material.
Detailed evidence and limits: docs/audio-investigation.md.

User reports normal known iPhone audio, with usual near-mute at one bar and audible
at two bars; user believes there is no in-ear sensor. Receiver general playback is
working. ESP32 audibility after the AVRCP synchronization fix remains untested;
no additional audible test or amplitude escalation performed.

Controlled post-fix test: connected/STARTED, confirmed peer volume 32, unchanged
5% cap and matching sample counters; user confirmed hearing the tone. Observed
silent-playback failure is resolved in this configuration. Headphone power-cycle
and iPhone multipoint tests remain pending; no additional playback initiated.

## Phase 2 acceptance continuation

- [x] Earbud case-close: observe disconnection and stopped PCM counter.
- [x] Earbud removal without pairing mode: observe automatic saved-pair reconnect, peer volume32 and media ready.
- [x] User reports iPhone connected and hears iPhone music.
- [ ] Sustained simultaneous iPhone/ESP32 connection and switch back to ESP32.
- [ ] ESP32 USB power-cycle recovery while iPhone stays connected.

Initial sustained multipoint attempt exposed loss of the ESP32 connection and no
recovery after phone playback paused. Corrections in progress: persistent rate-limited
saved-peer retries, guarding false connected-state inference from failed media ACKs,
and explicit media start/idle suspension so a permanent silence stream does not
occupy the headphones' media channel. No new pairing or amplitude change requested.
