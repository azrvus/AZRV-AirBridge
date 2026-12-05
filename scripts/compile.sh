#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cli=${ARDUINO_CLI:-/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli}
"$cli" compile --fqbn esp32:esp32:esp32 --build-path "$PWD/build/airbridge" firmware/airbridge
