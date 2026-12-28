#!/bin/sh
# URANUS 16 for the browser: the firmware's own code on web/wasm.c's stand-in host, and the cheat sheet -> site/
#   FM1_DOCK=path/to/fm1-dock web/build.sh        (needs clang with wasm-ld, python3 and npm; fm1-dock at build.yml's commit)
set -e
cd "$(dirname "$0")/.."
mkdir -p build site web/fonts
D="${FM1_DOCK:-fm1-dock}"
[ -f "$D/firmware/dock/hb_module.h" ] || { echo "no fm1-dock in $D (set FM1_DOCK)"; exit 1; }
if [ ! -f web/fonts/michroma-latin-400-normal.woff2 ]; then
    T=$(mktemp -d)
    (cd "$T" && npm pack --silent @fontsource/michroma@6.0.1 @fontsource/barlow-condensed@6.0.1 >/dev/null && for f in *.tgz; do tar xzf "$f" --one-top-level; done)
    cp "$T"/*michroma*/package/files/michroma-latin-400-normal.woff2 "$T"/*barlow*/package/files/barlow-condensed-latin-400-normal.woff2 \
       "$T"/*barlow*/package/files/barlow-condensed-latin-600-normal.woff2 web/fonts/
fi
clang --target=wasm32 -O2 -std=c99 -ffreestanding -fno-builtin -nostdlib -fvisibility=hidden -I"$D/firmware/dock" \
    -I"$D/firmware/gen" -Imodules/uranus88 \
    -Wl,--no-entry -Wl,--export-dynamic -Wl,--initial-memory=1048576 -o build/uranus88.wasm web/wasm.c
python3 web/cheat.py
python3 web/make.py
