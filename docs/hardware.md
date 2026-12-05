# Hardware verification

Verified on 2026-12-05 using esptool 5.3.1 over USB:
ESP32-D0WD-V3 revision 3.1, dual core, 240 MHz, 40 MHz crystal,
Wi-Fi and Bluetooth. Personal device addresses are intentionally omitted.
The chip is compatible with Bluetooth Classic A2DP; headphone compatibility
and simultaneous iPhone connection still require physical tests.

## Installed toolchain

- Arduino IDE bundled CLI 1.6.0
- Arduino ESP32 core 4.0.0, ESP-IDF 6.1.1
- FQBN `esp32:esp32:esp32` (generic original ESP32)
- Installed SDK enables Classic Bluetooth and A2DP.

Current build: run `scripts/bootstrap-a2dp.sh` then `scripts/compile.sh`, or set
ARDUINO_CLI to another CLI executable path. The dependency stays project-local.
The script compiles the Phase 2 application and preserved Phase 1 diagnostics;
it does not upload. Actual results: [Phase 1 results](phase1-results.md).

The diagnostics initialize the Bluetooth controller, Bluedroid and A2DP Source;
they do not start discovery, connect headphones, change Wi-Fi or play sound.
A successful asynchronous profile event is required for runtime acceptance.
No device identifiers are printed by application diagnostics.

## Flashing

The owner approved development firmware uploads on 2026-12-05. Full flash erase
still requires explicit approval. Existing device contents have not been backed
up. Do not erase flash or NVS. Close other serial monitors before upload.

Use Arduino IDE with ESP32 Dev Module, or Arduino CLI upload with FQBN
`esp32:esp32:esp32` and the detected USB serial port. For Phase 2 use
`--input-dir build/airbridge firmware/airbridge`. To restore Phase 1 diagnostics
use `--input-dir build/diagnostics firmware/diagnostics`. Never use a full erase
option for normal development uploads.

Monitor at 115200 baud. Confirm chip, flash size, heap, every initialization
result, and the A2DP profile event. Do not publish personal serial logs. If upload
cannot connect, request physical BOOT-button interaction; do not assume success.
