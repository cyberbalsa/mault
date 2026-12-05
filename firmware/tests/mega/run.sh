#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT

c++ -std=c++11 -Wall -Wextra "$here/unit.cpp" -o "$build/unit"
"$build/unit"
arduino-cli compile --fqbn arduino:avr:mega --build-path "$build/avr" "$here/../../main"
cc "$here/simulator.c" $(pkg-config --cflags --libs simavr) -o "$build/simulator"
MEGA_SIM="$build/simulator" MEGA_ELF="$build/avr/main.ino.elf" python3 "$here/test_protocol.py"
