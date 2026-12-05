#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cli=${ARDUINO_CLI:-/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli}
"$cli" compile --fqbn esp32:esp32:esp32 --library "$PWD/.local/libraries/ESP32-A2DP" --build-property 'compiler.c.elf.extra_flags=-Wl,--wrap=SBC_Encoder -Wl,--wrap=AVDT_WriteReqOpt -Wl,--wrap=esp_vhci_host_send_packet -Wl,--wrap=esp_vhci_host_register_callback' --build-path "$PWD/build/pipeline_diagnostics" firmware/pipeline_diagnostics
