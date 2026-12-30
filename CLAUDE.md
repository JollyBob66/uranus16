# URANUS 16: notes for whoever works on it next

A sixteen-voice Jupiter-8-flavoured firmware for the M-VAVE FM-1, plus the same code in the browser and a sound editor.
Live: https://jollybob66.github.io/uranus16/ (player), `/editor.html` (editor), `/cheatsheet.html`. Released through GitHub
releases, which The Firmware Hub reads. The owner writes Swedish: answer in short, plain Swedish. Everything on the site is in English;
the README exists in both languages and both must say the same.

## Where things are
- `modules/uranus88/`: the firmware module (the old project name lives on in the paths; do not rename it, saved sounds depend on the identity).
  `jp_engine.h` engine, `uranus88.c` screens, buttons, MIDI, storage, `jp_params.h` the 50 values of a sound with their CCs,
  `jp_presets.h` factory sounds (**generated**: edit `tools/make_presets.py` and `tools/classic_sounds.py`, run the former).
- `web/`: `wasm.c` stand-in host, `template.html` player, `editor.html` editor and library, `cheat.py` cheat sheet (must stay at two
  A4 pages), `make.py` puts them together from the firmware's own source.
- `tests/`: `host.c` holds all native tests, one mode each, on the stand-in FM-1 in `host_fm1.h`. `tests/editor/` drives the editor in Chrome.
- `fmhub.json`: the hub's card. `what` is cut at 300 characters and may hold no links; `play`, `editor`, `cheat` are link fields.

## Run it
    sh tests/setup.sh          # once: fm1-dock at the pinned commit, and the splash
    sh tests/run.sh            # native tests under ASan/UBSan, 18 modes, the last line must be "editor ok"
    sh web/build.sh            # site/
    sh tests/editor/run.sh     # editor tests in Chrome (playwright)
A push to `main` builds the firmware (the run's `packages` artifact is a test build) and publishes the site when `web/` or the module changed.
A GitHub release with tag `vX.Y.Z` builds `uranus16-X.Y.Z.fwsc` and attaches it. The hub picks it up within about three hours.
If "pages" fails with "No artifacts named github-pages", GitHub is having a bad moment: run it again a few minutes later.

To boot the finished file: fm1-emu (github.com/joakimeriksson/fm1-emu, `tests/emulator/fm1-emu.patch` adds a battery input), then
`fm1-emu --fwsc FILE --flash-chip uc25hq80 --ms 4500 --steps 9000000000 --quiet --keys '3600-4300:n5' --wav x.wav --snap 4300`
in a directory that has `work/`. It takes about four minutes. The splash shows for the first three seconds.

## Rules that must hold
- **Nobody's own sounds may be lost or changed.** A new factory sound goes only into a slot that is still empty (`slot_free`); a changed
  factory sound replaces the saved one only if that is untouched (the hashes in `jp_oldlib.h` and `lib_load`). Test with old banks before a release.
- Push test builds freely, but **release only when the owner has said yes**, and he tries it on his FM-1 first.
- The FM-1's own firmware is never in this repo. Licence GPL-3.0-only, like fm1-dock. No maker's sounds are copied: every sound is programmed here.
- Not affiliated with any synth maker: "in the spirit of the Roland Jupiter-8", never its logo or name on the device.
- A bank is 128 sounds of 62 bytes and may be 8176 bytes at most, so there is room for **one** more value per sound as it is stored now.
- `midi_send` has a queue of 64 messages and drops what does not fit: send a few per `draw()`.
- The FM-1 calls itself "Felucca" on USB. The editor never picks a device it does not recognise: 50 CCs would wreck another synth's sound.
- SAVE cannot be pressed over MIDI.

## The editor and the synth: CC 119
`0`, the letters (32..95), then `1` (a sound; its values came first as CCs) or `5` (the same sound, renamed). `3` from the editor every other
second means that it listens. Only then does the synth send `2`, all values and the name, when another sound is chosen on it.
A sound that no slot has shows `---`; SAVE then starts at the slot with that name, or the first free one.

## Next (ideas, nothing is decided)
- Editor: a panel for what all sounds share (LOW COMP, reverb, delay). The synth must learn to receive those.
- The whole bank to and from the synth over USB, as a backup (the host has a `data()` hook, 512-byte SysEx frames, computer to module only).
- Version 1.1 needs a new way to store sounds: 192 slots (96 per bank) give 23 more values per sound. Do that once, before the new functions:
  pulse width for VCO-2, an ENV-3 for pitch and pulse width so that the filter has ENV-1 to itself, flanger/phaser on a page of its own
  (MODE, RATE, DEPTH, FEEDBACK), soft overdrive. Also: a random sound, an oscilloscope.
- STL files of the desk stand on the web page, once it has been printed and fits.
