#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build/tests
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror tests/quiet_tone.cpp -o build/tests/quiet-tone
build/tests/quiet-tone
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined tests/wire_protocol.cpp -o build/tests/wire-protocol
build/tests/wire-protocol
python3 -m unittest discover -s tests -p 'test_*.py'
