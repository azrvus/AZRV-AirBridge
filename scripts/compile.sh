#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
cli=${ARDUINO_CLI:-/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli}
[ -d .local/libraries/ESP32-A2DP ] || {
  echo 'Run scripts/bootstrap-a2dp.sh to fetch the pinned project-local dependency.' >&2
  exit 1
}
"$cli" compile --fqbn esp32:esp32:esp32 --library "$PWD/.local/libraries/ESP32-A2DP" --build-path "$PWD/build/airbridge" firmware/airbridge
"$cli" compile --fqbn esp32:esp32:esp32 --build-path "$PWD/build/diagnostics" firmware/diagnostics
