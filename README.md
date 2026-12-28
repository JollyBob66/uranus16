# URANUS 16

*English · [Svenska](README.sv.md)*

A firmware for the **M-VAVE FM-1** that turns it into a sixteen-voice analog-style polysynth in the spirit of the great 1981 flagship. It is built on [fm1-dock](https://github.com/joakimeriksson/fm1-dock) (Joakim Eriksson) and [Dinghy](https://github.com/zvenson/dinghy) (zvenson). It installs in two ways:

- as a **firmware of its own** (`uranus16.fwsc`): the whole FM-1 becomes a URANUS 16, or
- as a **module** (`uranus88.dock`) in fm1-dock, beside its other synths.

GPL-3.0. An unofficial project, not affiliated with Roland or M-VAVE. You install firmware at your own risk.

## The sound

- **16 voices**: 8 on each CPU core. VOICES (on the GLOBAL page) chooses 8, 12 or 16, or **AUTO**, which drops voices by itself when the processor can't keep up. SPLIT and DUAL get 8 + 8.
- **VCO-1**: triangle, saw, pulse and square, with cross mod from VCO-2.
- **VCO-2**: sine, saw, pulse and noise, with sync to VCO-1 and fine tune.
- **Ranges**: 64'–2' for both VCOs.
- **VCO modulator**: LFO and ENV-1 bend VCO-1, VCO-2 or both. PWM by hand, by the LFO or by ENV-1.
- **Filter**: a non-resonant HPF, then a resonant 4-pole low-pass (24 dB, or a 12 dB tap) with soft saturation. It self-oscillates at full resonance.
- **Filter modulation**: ENV-1 or ENV-2, LFO, key follow and velocity.
- **Two ADSRs**, with key follow on the times. ENV-2 drives the VCA.
- **LFO**: triangle, saw, square and random, with a per-voice delay and VCA modulation (tremolo).
- **ANALOG**: pitch and filter drift a little differently in every voice.
- **Key assign**: POLY1 (rotating), POLY2, UNISON, SOLO and CHORD, plus portamento.
- **VOICE DEPTH**, as on a prologue: DUO in POLY (a second, detuned voice per key, and with 12 voices or more a third past 60 %: TRIO), sub oscillators in SOLO (−1 and −2 octaves), detune up to 50 cents in UNISON, and the chord type in CHORD (5th, sus2, m, Maj, sus4, m7, 7, 7sus4, Maj7, aug, dim, m7♭5, mMaj7, Maj7♭5).
- **Stereo chorus**, BBD style, modes I, II and I+II.
- **Reverb** (not on the original): ROOM, HALL or PLATE, with TIME and TONE. How much each sound gets (AMOUNT) is saved with the sound: none on the basses, more on pads and bells.
- **Arpeggiator**: UP, DOWN, U&D and RANDOM over 1–4 octaves, with HOLD.
- **Step sequencer**: 16 steps recorded from the keys, with rests, ties, gate, swing and transposing from the keys.
- **Split and dual**, as on the original: KEY MODE (GLO three times) gives WHOLE, SPLIT (the LOWER sound below the split point, the panel's sound above) or DUAL (both on every key), with eight voices per sound. LOWER is a stored sound, 1–256, with its own octave.
- **Two sequencer tracks**: track 1 plays like the keys (through the split), track 2 always plays the LOWER sound. REC records track 1, REC again track 2.
- **Early-80s analog-style drum machine**: BD, SD, LT, CP, RS, CB, CH and OH, each with TUNE, DECAY and LEVEL; eight patterns of 16 steps with an accent row, on the same clock as the arpeggiator and sequencer (swing too). MIDI channel 10 plays the drums.
- **256 sound slots, numbered 1–256**: 155 factory sounds in groups by type plus INIT on 156, 15 synth-pop sounds on 157–171, and 85 slots of your own on 172–256 (see *The sounds* below). Turn PRESETS fast to jump.
- **Smooth knobs**: cutoff, resonance, PW, mixer, level and more glide over about 30 ms instead of stepping, from the panel and over MIDI.
- **Aftertouch**: a hard press gives a gentle vibrato of its own (5.5 Hz, up to 20 cents). Normal playing leaves the pitch alone.
- **LIGHTS** (GLO four times): screen brightness in 8 steps, button lights OFF / GLOW / FULL, key LEDs OFF / PLAYED / ALL, and dimming after 1, 5 or 15 minutes.

## The sounds

Every factory sound is an original patch made for URANUS 16.

| Slots | Group | Sounds |
| --- | --- | --- |
| 1–20 | Brass & stabs | BRASS 1985, ARENA BRASS, BRASS SECT, SYNC BRASS, FAT POLY, WARM POLY, TWIN SAW, SOFT HORNS, BRIGHT BRASS, FANFARE, SAW STAB, STAB 12DB, OCTAVE STAB, FIFTH STAB, PWM BRASS, SLOW BRASS, BRASS SWELL, RESO BRASS, POWER STAB, VELO BRASS |
| 21–42 | Strings & pads | STRINGS 88, SPACE STRING, STRING ENS, OCTAVE STRGS, LOW STRINGS, SLOW STRINGS, PWM STRINGS, POLY PWM PAD, SOFT PAD 80S, POLY SWEEP, SWEEP PAD, WARM PAD, MINOR PAD, CHOIR PAD, VOX HUMANA, SLOW BLOOM, BOWED GLASS, GLASS PAD, HOLLOW PAD, NIGHT PAD, AIR PAD, RESO SWEEP |
| 43–64 | Leads | SYNC LEAD, UNISON LEAD, SQUARE LEAD, PWM LEAD, HEAVY UNISON, SAW LEAD, SOFT LEAD, FAT LEAD, SYNC SCREAM, GLIDE LEAD, RESO LEAD, PULSE LEAD, OCTAVE LEAD, FIFTH LEAD, SUPER UNISON, XMOD LEAD, BRASS LEAD, MONO HORN, SINE LEAD, WHISTLE, FLUTE, SOLO BELL |
| 65–86 | Bass | BASS EIGHT, OCTAVE BASS, SUB BASS, PWM BASS, SEQ BASS, ACID URANUS, ZAP BASS, SAW BASS, SQUARE BASS, PLUCK BASS, RUBBER BASS, FUNK BASS, DEEP BASS, RESO BASS, SYNC BASS, UNISON BASS, SOFT BASS, SEQ BASS 2, BOUNCE BASS, DIRTY BASS, PWM SUB, GLIDE BASS |
| 87–108 | Keys, plucks & bells | E-PIANO, SOFT EP, BELL EP, BRIGHT KEYS, POLY KEYS, CLAV 81, HARPSI, TREM ORGAN, ORGAN 8+4, PERC ORGAN, HARP SAW, SYNTH HARP, RESO PLUCK, PLUCK POLY, KALIMBA, MARIMBA, MALLET, GLASS BELLS, CROSS BELL, TUBE BELL, MUSIC BOX, DIGI BELL |
| 109–124 | Arpeggio & sequence | ARP PLUCK, ARP SAW, ARP SQUARE, ARP BLIP, ARP RESO, ARP GLASS, ARP SYNC, ARP WOOD, ARP STRING, SEQ PULSE, SEQ OCTAVE, SEQ ACID, SEQ HOLLOW, SEQ PERC, SEQ ZAP, RANDOM BLIPS |
| 125–140 | Atmosphere & soundtrack | SOLAR WIND, DARK DRONE, DEEP SPACE, OCEAN, THUNDER, ICE CAVE, DARK CHOIR, TENSION, ALIEN RADIO, SLOW MOTION, WINDY PEAK, FROZEN TIME, MACHINE HUM, LOST SIGNAL, HORIZON, MOVIE TITLES |
| 141–144 | Effects | COSMIC ZAP, SYNTH TOM, LASER, SIREN |
| 145–155 | 80s classics | HERO BRASS, NEON CHORDS, ITALO BASS, HI-NRG SEQ, NIGHT DRIVE, DREAM PAD 84, POP BELL, FUTURE HORN, CITY LIGHTS, CYBER PULSE, ARCADE LEAD |
| 156 | Init | INIT PATCH |
| 157–171 | Synth-pop | MONO PUNCH, STUDIO ARP, POP SAW LEAD, BRIGHT INTRO, ANVIL HIT, FACTORY BELL, IRON PAD, NEW ROMANTIC, ROMANTIC STB, STADIUM PAD, CRYSTAL LEAD, SYNTHPOP STR, GLASS ORGAN, DARK POP KEY, SUNSET LEAD |
| 172–256 | USER | your own (start as INIT) |

## MIDI

- **In**: notes, pitch bend, mod wheel (CC 1), aftertouch, sustain (CC 64), program change with bank select (CC 0: 0 for 1–128, 1 for 129–256), and a CC for every sound parameter (see the table). Channel 10 plays the drum machine.
- **Out**: the keys as notes, and every turn of a sound parameter as its CC, so a DAW can record your knob moves.
- **MIDI clock** (USB and Bluetooth): arpeggiator, sequencer and drum machine follow it, swing included. Start, Stop and Continue run PLAY. TEMPO then shows `EXT` and the measured tempo. Half a second without clock and it returns to its own tempo. (fm1-dock does not pass clock through from the DIN socket.)

| Page | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| VCO-1 | 14 wave | 15 range | 16 cross mod | 17 PW |
| VCO-2 | 18 wave | 19 range | 20 fine | 21 sync |
| VCO MOD | 22 LFO | 23 ENV-1 | 24 destination | 25 PWM source |
| MIXER | 26 VCO-1 | 27 VCO-2 | 28 HPF | 29 level |
| VCF | 74 cutoff | 71 resonance | 30 slope | 31 env mod |
| VCF MOD | 85 env | 86 LFO | 87 key follow | 88 velocity |
| ENV-1 | 102 A | 103 D | 104 S | 105 R |
| ENV-2 | 73 A | 75 D | 79 S | 72 R |
| LFO | 76 rate | 78 delay | 89 wave | 90 tremolo |
| CHORUS | 106 mode | 107 depth | 108 rate | 93 mix |
| VCA / KEY | 109 velocity | 110 env key follow | 5 portamento | 111 analog |
| KEY ASSIGN | 112 mode | 113 voice depth | 114 bend | 115 wheel |
| REVERB | 91 amount | | | |

The CC value 0–127 is scaled to the knob's range, so CC 14, for example, chooses among the four waveforms.

## The panel

| | |
| --- | --- |
| KNOB 1–4 | the page's four controls |
| SELECT | next page (19 pages) |
| ALGORITHM | the filter cutoff, on every page |
| PRESETS | sounds 1–256 (turn fast to jump) |
| EDIT | VCO-1 › VCO-2 › VCO MOD › MIXER |
| SEL | VCF › VCF MOD › VCA/KEY |
| ENV | ENV-1 / ENV-2 |
| LFO | LFO |
| FX | CHORUS, press again for REVERB (the chorus mode is knob 1) |
| GLO | KEY ASSIGN › GLOBAL (voices, tuning, the sequencer's key mode, stereo width) › KEY MODE (WHOLE / SPLIT / DUAL, LOWER sound, split point, octave) › LIGHTS (screen, buttons, keys, dimming) |
| ARP | arpeggiator on/off |
| SEQ | SEQUENCER › DRUM MACHINE › DRUM KIT. On the drum pages the 16 white keys are steps and the black keys choose the instrument (BD SD LT CP RS CB CH OH AC). |
| PLAY | starts/stops the drum machine and sequencer (DRUM MACHINE › PLAY chooses BOTH, DRUMS or SEQ) |
| REC | step recording of track 1, REC again track 2, REC again stores: the keys write steps, SEL a rest, EDIT a tie |
| SAVE | press SAVE, choose a slot with PRESETS, press SAVE again. Any other button cancels. |
| OCT− / OCT+ | octave |
| HOME | back to the first page (VCO-1). Hold for fm1-dock's menu. |

Safety nets from fm1-dock:
- Hold **OCT−** while switching the FM-1 on to start the USB rescue, where any firmware can be installed.
- The [FM-1 Firmware Hub](https://fm1.designburgapps.com) takes you back to the original firmware.

## Building

The chip's compiler (JieLi's clang) exists only for Linux x86-64. GitHub builds the firmware:

1. The workflow `.github/workflows/build.yml` builds on every push with the Firmware Hub's shared workflow ([zvenson/fm1-build](https://github.com/zvenson/fm1-build)). fm1-dock is fetched at a fixed commit.
2. Download the **packages** artifact from the run under the Actions tab: it holds `uranus16.fwsc`. A tag `v1.0` also publishes it as a release, with a build attestation.

## Installing

1. **Try it in the browser first.** Open [fm1-emu](https://joakimeriksson.github.io/fm1-emu) and choose `uranus16.fwsc`. The emulator runs the package unchanged.
2. **Make a backup and have the way back ready.** Download M-VAVE's V15 from m-vave.com/download.
3. **Install** with M-Flasher (choose `uranus16.fwsc` with CHOOSE FILE), or run `pip3 install mido python-rtmidi` and then `python3 tools/fm1_install.py uranus16.fwsc` from an fm1-dock checkout. The script asks before it writes anything. You can also install fm1-dock from [its page](https://joakimeriksson.github.io/fm1-dock/#install) and drop `uranus88.dock` on its console.

## Status

Tested on a real FM-1: all 16 voices with chorus on a big pad run at about 40 % CPU (shown on the screen's bottom line). With VOICES AUTO the firmware drops voices if it can't keep up. The sound engine, screen, MIDI clock and CCs are also tested on a computer under AddressSanitizer and UBSan. So far tried only on FM-1 units with the older flash chip.

## Thanks

- **fm1-dock** (the host and module interface): Joakim Eriksson.
- **Dinghy**: zvenson.
- **Felucca**: Leo Kuroshita / Hügelton Instruments.
- **SLOOP**: isod89.
