# Bluetooth Source setup and behavior

## Toolchain and build

Original ESP32 DEVKIT V1 only. Arduino ESP32 core 4.0.0 / ESP-IDF 6.1.1 and
ESP32-A2DP 1.8.12 at commit 83ea80a3c8ea35d3da5707774ed9dc9fa5497482 are the
verified combination. Run `scripts/bootstrap-a2dp.sh`, `scripts/test.sh`, and
`scripts/compile.sh`. Dependencies stay in ignored project-local storage.
Upload `build/airbridge` using ESP32 Dev Module / FQBN `esp32:esp32:esp32`.
Preserved Phase 1 diagnostics are in `firmware/diagnostics`.

## Initial target configuration

At serial 115200, send `target <exact Bluetooth advertised name>` before starting
the Source, then `start` when the headphones are in pairing mode. A target is
stored locally in NVS; do not commit it or private serial logs. Device names are
selection hints, not cryptographic identities. SSP and stack bonding are enabled.
Once configured, the Source starts automatically on boot and reconnects silently
using the saved peer. NVS errors stop startup rather than erasing storage.

For a saved peer, a pinned-library virtual handler keeps connection requests at
most once per 30 seconds instead of exhausting retries and relying on inquiry
visibility. A connecting-state guard prevents failed readiness ACKs from falsely
marking an absent peer connected. Neither recovery path clears bonds or requests
manual pairing. Changing target currently requires a restart before Source startup;
no automatic forget-bonds or erase command exists.

## Media lifecycle and volume

A connected idle device has audio_state=0 (suspended), often with no advancing PCM
counter. This is expected and lets the headphones render iPhone audio through the
other multipoint connection. Bluetooth connection and A2DP media state are separate.
The application prevents upstream's automatic continuous silence stream on boot.

After connection the application explicitly requests AVRCP volume32/127 and records
the peer's response separately from the local volume value. Tone requests require
both a connected peer and acknowledged volume32. They check readiness and resume
media asynchronously; samples begin after STARTED. Requests cancel after 30 seconds
or a disconnect, so they never replay automatically on reconnection.

## Explicit test commands

- `status`: connection, media state, local/peer volume, codec events, sample counters and heap.
- `tone`: two-second 440 Hz stereo tone, peak128/32768 (0.39%), 10 ms fades.
- `tone1`: two-second tone, cap327/32768 (0.998%), 10 ms fades.
- `tone5`: two-second tone, cap1638/32768 (4.9988%), 100 ms fades.
- `mute`: cancel pending generation, request zero samples and suspend active media.

All tests use signed 16-bit stereo PCM at 44.1 kHz and the supported stack SBC
encoder. A unity software volume controller avoids double attenuation. Headphone
volume is separate from PCM amplitude. Do not increase amplitude beyond the user's
approved cap. Start with low headphone volume; digital levels do not guarantee
acoustic loudness. No test plays on startup or reconnect.

Generation stops after 88,200 frames; after a drain margin the application requests
media SUSPEND while retaining Bluetooth connectivity. The paired iPhone can then
resume playback. Passive AVRCP media-key logging is enabled; commands do not trigger
a tone or change amplitude.

## Validation and limitations

[Phase 2 results](phase2-results.md) distinguishes actual hardware/user confirmation,
compilation and automated tests. [Investigation](audio-investigation.md) records
SBC/packet validation and the volume-control issue. Host tests check silence, finite
duration, peak bounds, frequency, fades and mute. They cannot test earbud acoustics,
radio coexistence or multipoint by themselves.

Wi-Fi is not enabled by Phase 2. Phase 3 must use Station Mode with the existing
router. No hotspot or additional hardware is required for the verified Bluetooth
path. Full flash erase remains outside normal development uploads.
