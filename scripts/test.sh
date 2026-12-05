#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror tests/quiet_tone.cpp -o build/tests/quiet-tone
build/tests/quiet-tone
