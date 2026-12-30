#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""An original riff in the bright 1980s arena-rock synth-brass style (two wide sawtooths, an open filter),
played by URANUS 16 over its own 808. python3 tools/demo_arena.py OUT.wav"""
import os, subprocess, sys
import numpy as np
from scipy.io import wavfile

SR, BPM = 44100, 132
BEAT = 60 / BPM
BAR = 4 * BEAT
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
P = {n: i for i, n in enumerate("V1WAVE V1RANGE XMOD PW V2WAVE V2RANGE V2FINE SYNC LFOVCO ENVVCO MODDEST PWMSRC MIX1 "
     "MIX2 HPF LEVEL CUTOFF RES SLOPE ENVMOD VCFENV VCFLFO KEYFLW VCFVEL A1 D1 S1 R1 A2 D2 S2 R2 LFORATE LFODELAY "
     "LFOWAVE TREM CHMODE CHDEPTH CHRATE CHMIX VCAVEL ENVKF PORTA ANALOG ASSIGN DETUNE BEND WHEEL".split())}
BARS = 8
ev = [(0, "P", 7, 0)]                                            # ARENA BRASS, made brighter and tighter
for k, v in dict(V1WAVE=1, V2WAVE=1, V2RANGE=3, V2FINE=71, MIX1=120, MIX2=120, CUTOFF=88, RES=8, ENVMOD=26,
                 A1=0, D1=70, S1=60, R1=40, A2=4, D2=70, S2=118, R2=46, HPF=24, CHMODE=1, CHMIX=45, ANALOG=55,
                 LEVEL=110, VCAVEL=10).items():
    ev.append((0, "V", P[k], v))


def at(bar, beat):
    return int((bar * BAR + beat * BEAT) * SR)


# an original progression and stab rhythm: E, B/D#, C#m7, A (add9), in E major
CH = [[64, 68, 71, 76], [63, 66, 71, 75], [61, 64, 68, 71], [57, 64, 69, 71]]
RHY = [(0, 0.45), (0.75, 0.45), (1.5, 0.95), (2.5, 0.45), (3.0, 0.9)]   # stabs: beat, length
for bar in range(BARS):
    c = CH[bar % 4]
    for beat, ln in (RHY if bar % 4 != 3 else [(0, 1.4), (1.5, 0.45), (2.0, 1.9)]):
        for n in c:
            ev += [(at(bar, beat), "N", n, 112), (at(bar, beat + ln), "F", n, 0)]
# the 808 under it: a rock beat, kick on 1 and 3 (and the "and" of 3), snare on 2 and 4, eighth hats
for bar in range(BARS):
    for beat in range(4):
        if beat in (0, 2):
            ev.append((at(bar, beat), "D", 36, 125))
        if beat == 2:
            ev.append((at(bar, beat + 0.5), "D", 36, 100))
        if beat in (1, 3):
            ev.append((at(bar, beat), "D", 38, 120)); ev.append((at(bar, beat), "D", 39, 70))
        ev.append((at(bar, beat), "D", 42, 90)); ev.append((at(bar, beat + 0.5), "D", 42, 60))
ev.append((at(BARS, 0), "D", 36, 125))
for n in CH[0]:
    ev += [(at(BARS, 0), "N", n, 112), (at(BARS, 3), "F", n, 0)]
ev.append((0, "G", 14, 112))                                     # the drum machine's level
end = int((BARS * BAR + 4 * BEAT + 2.0) * SR)
ev.sort(key=lambda e: (e[0], {"P": 0, "V": 0, "G": 0, "F": 1}.get(e[1], 2)))
txt = "".join(f"{f} {t} {a} {b}\n" for f, t, a, b in ev) + f"{end} E\n"
raw = os.path.join(ROOT, "build", "arena.raw")
subprocess.run([os.path.join(ROOT, "build", "song"), raw], input=txt.encode(), check=True)
x = np.fromfile(raw, dtype=np.float32).reshape(-1, 2)
x = x[:end]
x /= np.abs(x).max()
tail = int(1.5 * SR); x[-tail:] *= np.linspace(1, 0, tail)[:, None]
wavfile.write(sys.argv[1], SR, (x * 0.92 * 32767).astype(np.int16))
