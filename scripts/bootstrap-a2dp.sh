#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
revision=83ea80a3c8ea35d3da5707774ed9dc9fa5497482
destination="$PWD/.local/libraries/ESP32-A2DP"
if [ ! -d "$destination" ]; then
  mkdir -p .local/libraries
  git clone --no-checkout https://github.com/pschatzmann/ESP32-A2DP.git "$destination"
  git -C "$destination" checkout --detach "$revision"
fi
[ "$(git -C "$destination" rev-parse HEAD)" = "$revision" ] || {
  echo 'Unexpected ESP32-A2DP revision; refusing to modify existing dependency.' >&2
  exit 1
}
[ -z "$(git -C "$destination" status --porcelain)" ] || {
  echo 'ESP32-A2DP has local changes; refusing to use modified dependency.' >&2
  exit 1
}
