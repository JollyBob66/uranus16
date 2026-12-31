#!/bin/sh
# the native regression: every mode under ASan/UBSan; what a mode said is in build/log/
set -e
cd "$(dirname "$0")/.."
mkdir -p build/rt/wav out/screens out/m build/v103
python3 tools/patterns.py --check                   # the manuals' picture of the drum patterns
# every sound as in 1.0.3, to the sample: that version's module from its tag, and this one
for f in $(git ls-tree --name-only v1.0.3 modules/uranus88/); do git show "v1.0.3:$f" > "build/v103/$(basename "$f")"; done
cc -O2 -w -DJP_NO_SPLASH -Itests -Ibuild/v103 '-DJP_MODULE="../build/v103/uranus88.c"' tests/same.c -o build/same103 -lm
cc -O2 -w -DJP_NO_SPLASH -Itests -Imodules/uranus88 tests/same.c -o build/same -lm
./build/same103 build/same103.txt 2>/dev/null; ./build/same build/same.txt 2>/dev/null; cmp build/same103.txt build/same.txt; echo "same ok"
cc -O1 -g -Wall -Wextra -Wno-missing-field-initializers -fsanitize=address,undefined -fno-sanitize-recover=all -Itests -Imodules/uranus88 tests/host.c -o build/host_asan -lm
mkdir -p build/log
run() { l=$1; shift; { ./build/host_asan "$@" >"build/log/$l" 2>&1 || { echo "$l FAILED"; grep -E "^FAIL|ERROR|runtime error" "build/log/$l" | head -5; exit 1; }; echo "$l ok"; } & p="$p $!"; }
p=
for m in demo drums split chords vdepth; do run $m $m build/rt/$m.wav; done
cc -O1 -g -Wall -Wextra -Wno-missing-field-initializers -Wno-unused-function -fsanitize=address,undefined -fno-sanitize-recover=all -Itests -Imodules/uranus88 tests/screen.c -o build/screen_asan -lm
mkdir -p out/screens/pages
{ ./build/screen_asan out/screens/pages >build/log/screen 2>&1 || { echo "screen FAILED"; grep -E "^FAIL|ERROR|runtime error" build/log/screen | head -5; exit 1; }; echo "screen ok"; } & p="$p $!"
run wav wav build/rt/wav; run screens screens out/screens; run cutoff cutoff out/m; run splash splash out/m; run battery battery out/m
for m in midi voices saves store pw env3 flanger reverb delay touch keylights; do run $m $m x; done
bad=0; for q in $p; do wait "$q" || bad=1; done      # (all at once: a quarter of the time)
[ $bad = 0 ]
p=; run editor editor; wait $p                       # the last line: "editor ok"
