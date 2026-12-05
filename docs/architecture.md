# Architecture and dependency evaluation

Phase 1 diagnostics passed on hardware. Phase 2 adds Bluetooth Source discovery,
local target configuration, persistent reconnect via the pinned library and a
bounded quiet tone. Physical playback, reconnect, power-cycle recovery and iPhone
multipoint switching passed the recorded Phase 2 acceptance checks.
Clients, network transport/authentication, jitter buffering and Wi-Fi provisioning
remain unimplemented.

The planned path is desktop PCM → local authenticated datagrams → jitter buffer
→ A2DP Source SBC → headphones. ESP32 and computer remain router clients.
Wi-Fi/Bluetooth share the radio, so actual stability and latency must be measured.

## Phase 1 API verification

Local ESP-IDF 6.1.1 headers declare `esp_a2d_source_init`,
`esp_a2d_register_callback`, and the A2DP profile status event. Diagnostics compile
and link these APIs through Arduino; native ESP-IDF is not currently required.

[ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP) was evaluated at commit
`83ea80a3c8ea35d3da5707774ed9dc9fa5497482` (library version 1.8.12).
Its PCM callback API is provided by the installed SDK's
`esp_a2dp_legacy_api.h` (rather than `esp_a2dp_api.h`); the library includes
compatibility support. A temporary Arduino source probe compiles and links
against this exact checkout and installed core. This is compile compatibility,
not proof of runtime playback. See the upstream
[A2DP Source guide](https://github.com/pschatzmann/ESP32-A2DP/wiki/A2DP-Source).
No dependency has been installed, and no core downgrade is needed on current
evidence. Use this exact revision for Phase 2 and verify on physical hardware.

## Future security requirements

Generate a per-device secret securely; never commit it. Authenticate packet
headers and payloads, use fresh sessions and sequence replay windows, and bind
one active sender with a bounded lease. NVS storage alone is not encryption.
Choose credential storage and provisioning before implementing network audio.
