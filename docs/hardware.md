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

Run `scripts/compile.sh`, or set ARDUINO_CLI to another CLI executable path.
Actual runtime results: [Phase 1 results](phase1-results.md).
No library installation is required for Phase 1. This script only compiles.
The diagnostics initialize the Bluetooth controller, Bluedroid, and A2DP Source;
they do not start discovery, connect to headphones, change Wi-Fi, or play sound.
A successful asynchronous profile event must be observed before declaring
runtime initialization successful. No device identifiers are printed.

## Flashing — explicit approval required

The owner approved development firmware uploads on 2026-12-05.
Flashing replaces the existing application. Existing device contents have not
been backed up. Do not erase flash or NVS during diagnostics. Before upload,
close Arduino Serial Monitor and any other app using the USB port. Full flash erase still requires explicit approval. After approval, use Arduino IDE
with ESP32 Dev Module and the detected USB serial port, or Arduino CLI upload
with the same FQBN and `build/airbridge` input directory.

Monitor at 115200 baud. Confirm chip, flash size, heap, every initialization
result, and the A2DP profile event. Do not publish personal serial logs. If upload
cannot connect, request physical BOOT-button interaction; do not assume success.
