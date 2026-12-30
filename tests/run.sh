#!/bin/sh
# the native regression: every mode under ASan/UBSan
set -e
cd "$(dirname "$0")/.."
mkdir -p build/rt/wav out/screens out/m
cc -O1 -g -Wall -Wextra -Wno-missing-field-initializers -fsanitize=address,undefined -fno-sanitize-recover=all -Itests -Imodules/uranus88 tests/host.c -o build/host_asan -lm
for m in demo drums split chords vdepth; do ./build/host_asan $m build/rt/$m.wav >/dev/null; echo "$m ok"; done
./build/host_asan wav build/rt/wav >/dev/null; echo "wav ok"
./build/host_asan screens out/screens >/dev/null; echo "screens ok"
./build/host_asan midi x >/dev/null; echo "midi ok"
./build/host_asan voices x >/dev/null; echo "voices ok"
./build/host_asan saves x >/dev/null 2>&1; echo "saves ok"
./build/host_asan reverb x >/dev/null 2>&1; echo "reverb ok"
./build/host_asan delay x >/dev/null 2>&1; echo "delay ok"
./build/host_asan cutoff out/m >/dev/null 2>&1; echo "cutoff ok"
./build/host_asan splash out/m >/dev/null 2>&1; echo "splash ok"
./build/host_asan battery out/m; echo "battery ok"
./build/host_asan touch >/dev/null; echo "touch ok"
./build/host_asan keylights >/dev/null; echo "keylights ok"
./build/host_asan editor >/dev/null; echo "editor ok"
