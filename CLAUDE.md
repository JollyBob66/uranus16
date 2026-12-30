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
- `web/fm1bank.js`: the FM-1's banks over USB and the `.hbk` file, for the editor's **My FM-1** (`make.py` puts it in the page).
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

## Backup of the FM-1's sounds (editor, Library, My FM-1)
fm1-dock itself hands out and takes a module's banks over USB (SysEx `F0 7D 48 42`: LIST 0x02, BANKS 0x24, READ 0x25, WRITE 0x26), so it works
with every version since 1.0 and needs nothing of the firmware. A `.hbk` is fm1-dock's own preset file, the same as its page and `tools/dock.py` make.
- Restore: file checked, FM-1 read and **made into a file**, the slots that change shown, and only after a yes: read again (changed since: a new list),
  written, read back, compared. Only a bank that differs is written, and right before the order to write (`E`) the unit's list is asked once more, so that a
  SAVE pressed meanwhile is never written over. Never use BANK_ERASE (0x27). Keep it like that.
- A page cannot know that a file was really made (Cancel in the save dialog, downloads blocked). So never say that it was, and what a restore writes over
  is kept in the browser too (localStorage `uranus16.before`, the last five).
- The write starts the module again: what the settings had not stored yet is lost, and it then tells the editor which sound it has. `wr` in `editor.html`
  makes the editor deaf and silent until it has sent its own sound again.
- **fm1-dock loses about one message in a hundred that comes to it** (`platform_poll`: one that arrives between its own look and `ota_service`'s is
  thrown away). Whatever talks to it has to ask again, and a list has to be checked against the count in its end, or a backup is half without a word.
- After a name's 0 the real FM-1 sends whatever was in its memory; fm1-dock's simulated device sends zeros.
- Not in the file: sounds that were never saved, sequences, drum patterns, settings. Those need new firmware.
- Known and left: with two FM-1s connected only the first can be used; when all nine bank places are taken, a new bank takes the place of one whose synth is
  no longer installed (as SAVE does); on 1.0 to 1.0.2 the list shows slot 81 as 1.0.3 would.
- Tests: `tests/editor/backup.py` (and `backup.py lost`) against the simulated device, and against a finished `.fwsc` in fm1-emu:
  `node tests/emulator/backup.mjs FM1-LIVE FILE.fwsc` (about 20 s; run it on every released file when `fm1bank.js` changes).
- **When 1.1 stores sounds in a new way:** add its magic and size to `KINDS` in `fm1bank.js`, raise `version` in `module.cfg`, and refuse to write a
  1.1 bank to an older version (the file and LIST both carry the version). An older synth would not understand the bank and would start empty.

## What the owner has decided
- Few but really good sounds in each group, the classics first, numbered straight through. Few *effect* sounds (that is not about chorus, delay or flanger).
- Of the three EYES sounds only EYES BASS stays (sound 81). EYES HIT and EYES BLIP do not come back.
- "Jupiter" has to be in the hub card's text, so that a search for it finds this. The editor has to be easy to find everywhere.
- Sounds are judged by ear on a real FM-1, and CPU load is measured there too: neither is settled by a test here.

## Next (ideas, nothing is decided)
- Editor: a panel for what all sounds share: LOW COMP (GAIN, DRUMS), REVERB (TYPE, TIME, TONE), DELAY (TIME, REPEATS, MODE). The synth must learn to receive those
  over USB. LOW COMP is not heard in the browser until then, so the bass can sound thinner there than on the synth.
- STL files of the desk stand on the web page, once it has been printed and fits.

### Version 1.1 (wished for: pulse width for VCO-2, an envelope for the filter alone, fewer slots with more in each, a flanger)
**Storage first, and once**, before the new functions. A sound is 62 bytes (50 values, 12 letters), and only one more value fits as it is now. Factory sounds
taken away save nothing: an empty slot is as large. Two ways:
- *192 slots* (suggested): 96 a bank, 23 more values a sound. Program changes can keep their numbers: bank 0 = 1-128, bank 1 = 129-192.
- *7-bit values*: 8 more values, 256 slots stay.

All of the larger choices below take 10 values: ENV-3 four, PW 2 one, flanger four, overdrive one.
- **VCO-2 pulse width.** Small: SQR as a fifth wave on VCO-2, last in the list so that old sounds are untouched; no new value. Larger: a page PULSE WIDTH
  with P.WIDTH, PW 2 (the difference, 0 = as today) and PWM; one value.
- **Envelope.** The filter keeps ENV-1, pitch and pulse width get their own. Small: one knob MOD DECAY, 0 follows ENV-1; one value. Larger (suggested): a whole ENV-3.
- **Flanger/phaser.** Suggested: a page of its own under FX, MODE (OFF, FLANGER, PHASER), RATE, DEPTH, FEEDBACK, beside the chorus. Small: more modes on the chorus page,
  without feedback and never together with the chorus.
- Also: soft overdrive, a random sound, an oscilloscope.

To remember when it is built:
- Old sounds are converted by themselves at the first start. Test with real banks from 1.0 to 1.0.3 (`tests/emulator/backup.mjs` reads them out).
- Own sounds in 193-256 move to free slots, and the screen says so if they do not all fit. The LOWER sound in the settings can point there and has to follow.
- Editor files and the library keep values by name: a new value needs a default when an old file is opened. New values need CCs of their own (119 is taken).
- Both READMEs, the cheat sheet (two pages) and the hub card say how many slots and sounds there are.
