#!/bin/sh
# the browser editor in Chrome: its controls, its library, and the whole of it against a running copy of the firmware
#   FM1_DOCK=path/to/fm1-dock tests/editor/run.sh      (after web/build.sh; needs python3 with playwright, and google-chrome)
set -e
cd "$(dirname "$0")/../.."
D="${FM1_DOCK:-fm1-dock}"; mkdir -p build/editor
# the firmware again, with a midi_send that can be read: the test's FM-1
sed 's|^static void f_midi_send(.*|static uint8_t mq[8192]; static uint32_t mqn; static void f_midi_send(uint32_t a, uint32_t b, uint32_t c) { if (mqn < 8100u) { mq[mqn++] = (uint8_t)a; mq[mqn++] = (uint8_t)b; mq[mqn++] = (uint8_t)c; } }\nEXPORT uint8_t *t_q(void) { return mq; }\nEXPORT uint32_t t_n(void) { uint32_t n = mqn; mqn = 0; return n; }|' web/wasm.c > web/wasm_t.c
echo 'EXPORT uint8_t *t_now(void) { static uint8_t v[NP]; uint32_t i; for (i = 0; i < NP; i++) v[i] = jp_p[i]; return v; } EXPORT void t_page(uint32_t p) { page = (uint8_t)p; } EXPORT uint8_t *t_buf(void) { static uint8_t b[HB_DATA_MAX]; return b; } EXPORT int t_data(uint32_t n) { return hb_module.data(t_buf(), n); } EXPORT void t_rec(uint32_t v) { jp_seq_rec = (uint8_t)v; } EXPORT uint32_t t_pattern(void) { return jp_g[G_PATTERN]; }' >> web/wasm_t.c
trap 'rm -f web/wasm_t.c' EXIT
clang --target=wasm32 -O2 -std=c99 -ffreestanding -fno-builtin -nostdlib -fvisibility=hidden -I"$D/firmware/dock" -I"$D/firmware/gen" -Imodules/uranus88 \
    -Wl,--no-entry -Wl,--export-dynamic -Wl,--initial-memory=1048576 -o build/editor/synth.wasm web/wasm_t.c
cat > build/editor/c.c <<'C'
#include <stdint.h>
#include <stdio.h>
#include "hb_module.h"
int main(void) { FILE *f = fopen("build/editor/enc", "w"); fprintf(f, "%u", (unsigned)(HB_EV_ENC | HB_ENC_PRESETS)); fclose(f);
    f = fopen("build/editor/ev", "w"); fprintf(f, "[%u,%u,%u]", (unsigned)(HB_EV_BTN_DOWN | HB_BTN_ENV), (unsigned)(HB_EV_BTN_DOWN | HB_BTN_EDIT), (unsigned)(HB_EV_ENC | HB_ENC_KNOB1)); fclose(f);
    f = fopen("build/editor/save", "w"); fprintf(f, "%u", (unsigned)(HB_EV_BTN_DOWN | HB_BTN_SAVE)); fclose(f); return 0; }
C
cc -w -I"$D/firmware/dock" build/editor/c.c -o build/editor/c && build/editor/c
for t in sounds tabs rhythm onfm1 library synth player backup; do python3 tests/editor/$t.py > build/editor/$t.log 2>&1 & done      # (each has a port of its own)
for t in lost store beats new "cut 1" "cut 2" "cut 3"; do python3 tests/editor/backup.py $t > "build/editor/$t.log" 2>&1 & done; wait
for t in sounds tabs rhythm onfm1 library synth player backup lost store beats new "cut 1" "cut 2" "cut 3"; do grep -q KLART "build/editor/$t.log" && echo "$t ok" || { cat "build/editor/$t.log"; exit 1; }; done
