#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""KALLA DRÖMMAR: an original, cold early-80s synth-pop tune in F minor (a hypnotic sixteenth-note bass ostinato,
string pads, a sparse lead, a drum machine), played entirely by URANUS 16: synths and its own 808 (build/song).
  python3 tools/song_drommar.py OUT.wav"""
import os, subprocess, sys
import numpy as np
from scipy.io import wavfile

SR, BPM = 44100, 124
BEAT = 60 / BPM
BAR = 4 * BEAT
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TMP = os.path.join(ROOT, "build", "parts2")
os.makedirs(TMP, exist_ok=True)
P = {n: i for i, n in enumerate("V1WAVE V1RANGE XMOD PW V2WAVE V2RANGE V2FINE SYNC LFOVCO ENVVCO MODDEST PWMSRC MIX1 "
     "MIX2 HPF LEVEL CUTOFF RES SLOPE ENVMOD VCFENV VCFLFO KEYFLW VCFVEL A1 D1 S1 R1 A2 D2 S2 R2 LFORATE LFODELAY "
     "LFOWAVE TREM CHMODE CHDEPTH CHRATE CHMIX VCAVEL ENVKF PORTA ANALOG ASSIGN DETUNE BEND WHEEL".split())}

FORM = [("intro", 4), ("a", 8), ("b", 8), ("break", 4), ("b2", 8), ("outro", 4)]
LEN = dict(FORM)
starts, t = {}, 0
for name, n in FORM:
    starts[name] = t
    t += n
TOTAL = t

PROG = ["Fm", "Db", "Eb", "Cm"]
ROOTS = {"Fm": 41, "Db": 37, "Eb": 39, "Cm": 36}                 # the bass, an octave and a 16' below
CHORDS = {"Fm": [53, 56, 60, 65], "Db": [53, 56, 61, 65], "Eb": [55, 58, 63, 67], "Cm": [55, 60, 63, 67]}
RIFF = [0, 12, 0, 7, 0, 12, 10, 0, 0, 12, 0, 7, 3, 12, 7, 10]     # the ostinato, over each chord's root


class Part:
    def __init__(self, patch, tweaks=None):
        self.ev = [(0, "P", patch, 0)] + [(0, "V", P[k], v) for k, v in (tweaks or {}).items()]

    def at(self, bar, beat):
        return int((bar * BAR + beat * BEAT) * SR)

    def note(self, bar, beat, length, n, vel=100):
        self.ev += [(self.at(bar, beat), "N", n, vel), (self.at(bar, beat + length), "F", n, 0)]

    def param(self, bar, beat, k, v):
        self.ev.append((self.at(bar, beat), "V", P[k], int(v)))

    def drum(self, bar, beat, gm, vel):
        self.ev.append((self.at(bar, beat), "D", gm, int(vel)))

    def render(self, name):
        end = int((TOTAL * BAR + 4) * SR)
        ev = sorted(self.ev, key=lambda e: (e[0], {"P": 0, "V": 0, "F": 1}.get(e[1], 2)))
        txt = "".join(f"{f} {t} {a} {b}\n" for f, t, a, b in ev) + f"{end} E\n"
        raw = os.path.join(TMP, name + ".raw")
        subprocess.run([os.path.join(ROOT, "build", "song"), raw], input=txt.encode(), check=True)
        x = np.fromfile(raw, dtype=np.float32).reshape(-1, 2)
        out = np.zeros((end, 2), np.float32)
        out[:min(end, len(x))] = x[:end]
        return out


def bars(*secs):
    for s in secs:
        for b in range(LEN[s]):
            yield starts[s] + b, PROG[b % 4], b, s


# the bass: a tight sawtooth on sixteenths, its filter opening through the song
bass = Part(4, dict(V1WAVE=1, V1RANGE=2, V2WAVE=2, V2RANGE=2, V2FINE=66, PW=50, MIX1=120, MIX2=70, CUTOFF=34,
                    RES=60, ENVMOD=60, D1=58, S1=0, R1=30, A2=0, D2=64, S2=70, R2=24, VCAVEL=40, VCFVEL=50,
                    ASSIGN=0, LEVEL=110, ANALOG=50, CHMODE=0))
for bar, ch, b, sec in bars("intro", "a", "b", "break", "b2", "outro"):
    cut = {"intro": 26 + b * 3, "a": 40, "b": 46, "break": 28 + b * 5, "b2": 50, "outro": 46 - b * 4}[sec]
    bass.param(bar, 0, "CUTOFF", cut)
    if sec == "outro" and b == 3:
        bass.note(bar, 0, 2, ROOTS[ch], 110)
        continue
    for i, o in enumerate(RIFF):
        bass.note(bar, i * 0.25, 0.18, ROOTS[ch] + o, 120 if i % 4 == 0 else 92)

# strings: slow and wide
pad = Part(1, dict(LEVEL=84, A2=90, R2=96, CUTOFF=70, CHMODE=3, CHMIX=90))
for bar, ch, b, sec in bars("a", "b", "b2", "outro"):
    for n in CHORDS[ch]:
        pad.note(bar, 0, 3.97, n, 84)

choir = Part(11, dict(LEVEL=100))
for bar, ch, b, sec in bars("break"):
    for n in CHORDS[ch]:
        choir.note(bar, 0, 3.97, n + 12, 90)

# the lead: few notes, long ones, a delayed vibrato
MEL = [(0, 2, 72), (2, 1, 75), (3, 1, 72), (4, 3, 73), (7, 1, 70), (8, 2, 70), (10, 1, 67), (11, 1, 70),
       (12, 4, 72)]
MEL2_END = [(12, 2, 67), (14, 2, 68)]
lead = Part(20, dict(V1WAVE=1, V2WAVE=3, V2RANGE=4, MIX1=110, MIX2=50, CUTOFF=74, RES=36, ENVMOD=24, LFOVCO=26,
                     LFODELAY=70, LFORATE=82, PORTA=24, LEVEL=110, CHMODE=1, CHMIX=60))
for sec in ("b", "b2"):
    for rep in range(2):
        mel = MEL[:-1] + MEL2_END if rep else MEL
        for beat, ln, n in mel:
            lead.note(starts[sec] + rep * 4, beat, ln * 0.95, n, 110)

# glass bells: a counter-line in the second B
bells = Part(6, dict(LEVEL=80))
for bar, ch, b, sec in bars("b2"):
    tones = CHORDS[ch]
    for i, beat in enumerate((0.5, 1.5, 2.75, 3.5)):
        bells.note(bar, beat, 0.4, tones[(i + b) % 4] + 24, 70)

# the drum machine, URANUS 16's 808: kick on every beat from A, claps on 2 and 4, eighths of hat
drums = Part(4, dict(LEVEL=0))
for bar, ch, b, sec in bars("intro", "a", "b", "break", "b2", "outro"):
    last = bar == TOTAL - 1
    for beat in range(4):
        if sec in ("a", "b", "b2") or (sec == "outro" and not last) or (sec == "intro" and b >= 2 and beat in (0, 2)):
            drums.drum(bar, beat, 36, 120)
        if sec in ("a", "b", "b2", "outro") and beat in (1, 3) and not last:
            drums.drum(bar, beat, 39, 110)
        if sec != "break" and not last:
            drums.drum(bar, beat + 0.5, 42, 100)
            if sec in ("b", "b2"):
                drums.drum(bar, beat + 0.25, 42, 50)
                drums.drum(bar, beat + 0.75, 42, 60)
        if last:
            break
    if sec == "break":
        drums.drum(bar, 1, 39, 80); drums.drum(bar, 3, 39, 80)
    if sec in ("b", "b2") and b % 4 == 3:
        drums.drum(bar, 3.5, 46, 90)
for sec in ("a", "b", "b2"):                                       # a tom fill into each part
    for i, n in enumerate((50, 47, 45, 43)):
        drums.drum(starts[sec] - 1, 2 + i * 0.5, 45, 110)

parts = {"bass": (bass, 1.8), "pad": (pad, 0.5), "choir": (choir, 0.5), "lead": (lead, 0.7),
         "bells": (bells, 0.5), "drums": (drums, 1.5)}
tr = {}
for name, (p, g) in parts.items():
    print("rendering", name, flush=True)
    tr[name] = p.render(name) * g
N = len(tr["bass"])


def delay(x, beats, fb, mix):
    d = int(beats * BEAT * SR)
    y = np.zeros_like(x)
    for k in range(1, 6):
        sh = np.zeros_like(x)
        if d * k < len(x):
            sh[d * k:] = x[:-d * k]
        if k % 2:
            sh = sh[:, ::-1]
        y += sh * mix * fb ** (k - 1)
    return y


tr["lead"] += delay(tr["lead"], 0.75, 0.5, 0.35)
tr["bells"] += delay(tr["bells"], 0.5, 0.45, 0.4)
mix = sum(tr.values())
tail = int(2.5 * SR)
mix[-tail:] *= np.linspace(1, 0, tail)[:, None]
mix = np.tanh(mix / np.abs(mix).max() * 1.25) / np.tanh(1.25) * 0.93
wavfile.write(sys.argv[1], SR, (mix * 32767).astype(np.int16))
print(f"{TOTAL} bars, {len(mix) / SR:.1f} s")
