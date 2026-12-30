#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""NOTTE SU FM-1: an italo disco tune played by URANUS 16 (every synth part is the module's own engine, one
render per part, build/song); the drums are drawn here in numpy, as a drum machine would be beside the synth.
  python3 tools/song_notte.py OUT.wav"""
import subprocess, sys, os
import numpy as np
from scipy.io import wavfile

SR = 44100
BPM = 120
BEAT = 60 / BPM
BAR = 4 * BEAT
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TMP = os.path.join(ROOT, "build", "parts")
os.makedirs(TMP, exist_ok=True)

P = {n: i for i, n in enumerate("V1WAVE V1RANGE XMOD PW V2WAVE V2RANGE V2FINE SYNC LFOVCO ENVVCO MODDEST PWMSRC MIX1 "
     "MIX2 HPF LEVEL CUTOFF RES SLOPE ENVMOD VCFENV VCFLFO KEYFLW VCFVEL A1 D1 S1 R1 A2 D2 S2 R2 LFORATE LFODELAY "
     "LFOWAVE TREM CHMODE CHDEPTH CHRATE CHMIX VCAVEL ENVKF PORTA ANALOG ASSIGN DETUNE BEND WHEEL".split())}
PATCH = dict(BRASS=0, STRINGS=1, SYNC_LEAD=2, PWM_PAD=3, BASS=4, BELLS=6, ARENA=7, ARP=8, UNISON=9, CHOIR=11,
             TOM=18, ZAP=19, SQUARE=20)

# A minor, the four chords of every italo record: Am F C G (one bar each)
CHORDS = {"Am": [57, 60, 64, 69], "F": [53, 57, 60, 65], "C": [55, 60, 64, 67], "G": [55, 59, 62, 67],
          "Em": [52, 55, 59, 64]}
ROOTS = {"Am": 45, "F": 41, "C": 48, "G": 43, "Em": 40}
PROG = ["Am", "F", "C", "G"]

# the song, bar by bar: (section, bars)
FORM = [("intro", 4), ("verse", 8), ("hook", 8), ("break", 4), ("hook2", 8), ("outro", 4)]
starts, t = {}, 0
for name, n in FORM:
    starts[name] = t
    t += n
TOTAL_BARS = t


class Part:
    def __init__(self, patch, tweaks=None):
        self.ev = [(0, "P", patch, 0)]
        for k, v in (tweaks or {}).items():
            self.ev.append((0, "V", P[k], v))

    def note(self, bar, beat, length, n, vel=100):
        t0 = (bar * BAR + beat * BEAT)
        a = int(t0 * SR)
        b = int((t0 + length * BEAT) * SR)
        self.ev.append((a, "N", n, vel))
        self.ev.append((b, "F", n, 0))

    def param(self, bar, beat, k, v):
        self.ev.append((int((bar * BAR + beat * BEAT) * SR), "V", P[k], int(v)))

    def render(self, name):
        end = int((TOTAL_BARS * BAR + 4) * SR)
        ev = sorted(self.ev, key=lambda e: (e[0], 0 if e[1] in "PV" else 1 if e[1] == "F" else 2))
        txt = "".join(f"{f} {t} {a} {b}\n" for f, t, a, b in ev) + f"{end} E\n"
        raw = os.path.join(TMP, name + ".raw")
        subprocess.run([os.path.join(ROOT, "build", "song"), raw], input=txt.encode(), check=True)
        x = np.fromfile(raw, dtype=np.float32).reshape(-1, 2)
        out = np.zeros((end, 2), np.float32)
        out[:min(end, len(x))] = x[:end]
        return out


def bars(*names):
    for name in names:
        s = starts[name]
        n = dict(FORM)[name]
        for b in range(n):
            yield s + b, PROG[b % 4], b


# ---------------------------------------------------------------- the synth parts
BASS_GAIN = float(os.environ.get("BASS_GAIN", "1.6"))
MORE_BASS = os.environ.get("MORE_BASS") == "1"
BASS_STYLE = os.environ.get("BASS_STYLE", "")                # "" the short pluck, "saw" or "pulse": held notes
BASS_TONE = {
    "": dict(CUTOFF=50, RES=46, ENVMOD=58, D2=64, S2=30, R2=30, D1=60, S1=8),
    "saw": dict(V1WAVE=1, V1RANGE=2, V2WAVE=1, V2RANGE=2, V2FINE=68, MIX1=120, MIX2=100, CUTOFF=52, RES=34,
                ENVMOD=44, D1=72, S1=46, R1=40, A2=2, D2=80, S2=112, R2=38, VCAVEL=20, ANALOG=60),
    "pulse": dict(V1WAVE=2, V1RANGE=2, PW=74, PWMSRC=1, LFORATE=40, V2WAVE=2, V2RANGE=1, MIX1=120, MIX2=80,
                  CUTOFF=54, RES=30, ENVMOD=40, D1=72, S1=50, R1=40, A2=2, D2=80, S2=112, R2=38, VCAVEL=20,
                  ANALOG=60),
}[BASS_STYLE]
BASS_LEN = 0.47 if BASS_STYLE else 0.32                      # held: each eighth up to the next
bass = Part(PATCH["BASS"], BASS_TONE)
bass_secs = ("intro", "verse", "hook", "break", "hook2", "outro") if MORE_BASS else ("verse", "hook", "hook2", "outro")
if MORE_BASS:                                                # the break: the bass alone, its filter opening
    for i in range(32):
        bass.param(starts["break"], i * 0.5, "CUTOFF", 24 + i * 26 / 31)
    bass.param(starts["verse"], 0, "CUTOFF", 54)
    bass.param(starts["intro"], 0, "CUTOFF", 34)
for bar, ch, b in bars(*bass_secs):
    r = ROOTS[ch]
    if MORE_BASS and bar < starts["intro"] + 2:
        continue
    if dict(FORM)["outro"] and bar >= starts["outro"] + 3:
        bass.note(bar, 0, 3.5, r, 110)
        continue
    for i in range(8):                                       # the octave bass: low, high, low, high...
        bass.note(bar, i * 0.5, BASS_LEN, r + (12 if i % 2 else 0), 118 if i % 2 == 0 else 96)

arp = Part(PATCH["ARP"], dict(CUTOFF=46, RES=52, ENVMOD=66, D2=72, R2=60, CHMIX=70))
for bar, ch, b in bars("intro", "verse", "hook", "break", "hook2", "outro"):
    tones = CHORDS[ch]
    seq = tones + [tones[1] + 12, tones[2] + 12, tones[3] + 12, tones[2] + 12]
    up = [seq[i % len(seq)] for i in [0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 2, 1, 2, 3]]
    for i in range(16):
        arp.note(bar, i * 0.25, 0.2, up[i] + 12, 72 + (24 if i % 4 == 0 else 0))

pad = Part(PATCH["STRINGS"], dict(LEVEL=92, A2=78, R2=88))
for bar, ch, b in bars("verse", "hook", "break", "hook2", "outro"):
    for n in CHORDS[ch]:
        pad.note(bar, 0, 3.95 if bar != TOTAL_BARS - 1 else 4.0, n, 90)

# the hook: four bars, twice, the second ending up on A
HOOK = [
    (0, 1, 76), (1, 0.5, 81), (1.5, 0.5, 79), (2, 1, 76), (3, 0.5, 74), (3.5, 0.5, 76),
    (4, 1.5, 77), (5.5, 0.5, 76), (6, 1, 74), (7, 1, 72),
    (8, 1, 72), (9, 0.5, 74), (9.5, 0.5, 76), (10, 1.5, 79), (11.5, 0.5, 76),
    (12, 1, 74), (13, 1, 71), (14, 2, 74),
]
HOOK_END = [(12, 0.5, 74), (12.5, 0.5, 76), (13, 1, 79), (14, 2, 81)]


def hook_notes(second):
    body = [h for h in HOOK if not (second and h[0] >= 12)]
    return body + (HOOK_END if second else [])


lead = Part(PATCH["SYNC_LEAD"], dict(PORTA=14, ENVVCO=64, LEVEL=104, CHMIX=55))
for sec in ("hook", "hook2"):
    s = starts[sec]
    for rep in range(2):
        for beat, ln, n in hook_notes(rep == 1):
            lead.note(s + rep * 4, beat, ln * 0.92, n, 110)

bells = Part(PATCH["BELLS"], dict(LEVEL=96))
for rep in range(1):                                         # the hook in the break, on bells
    for beat, ln, n in hook_notes(True):
        bells.note(starts["break"], beat, ln, n + 12, 92)
for beat, ln, n in hook_notes(False)[:10]:                  # and a hint of it in the intro
    bells.note(starts["intro"] + 2, beat, ln, n + 12, 70)

brass = Part(PATCH["ARENA"], dict(LEVEL=96, D2=70, S2=60, R2=50))
for bar, ch, b in bars("hook2"):
    for beat in (0, 2.5):
        for n in CHORDS[ch]:
            brass.note(bar, beat, 0.6 if beat == 0 else 1.2, n + 12, 105)

zap = Part(PATCH["ZAP"], dict(LEVEL=90))
for sec in ("verse", "hook", "hook2"):
    zap.note(starts[sec], 0, 1.0, 84, 110)

toms = Part(PATCH["TOM"], dict(LEVEL=116))                   # the Simmons-style fill before each section
for sec in ("verse", "hook", "break", "hook2"):
    b = starts[sec] - 1
    for i, n in enumerate([62, 59, 55, 52]):
        toms.note(b, 2 + i * 0.5, 0.4, n, 120)

synths = {
    "bass": (bass, BASS_GAIN), "arp": (arp, 0.8), "pad": (pad, 0.4), "lead": (lead, 1.0), "bells": (bells, 0.6),
    "brass": (brass, 0.55), "zap": (zap, 0.4), "toms": (toms, 0.8),
}
tracks = {}
for name, (part, g) in synths.items():
    print("rendering", name, flush=True)
    tracks[name] = part.render(name) * g
N = len(next(iter(tracks.values())))

# ---------------------------------------------------------------- the drum machine
rng = np.random.default_rng(88)


def env(n, tau):
    return np.exp(-np.arange(n) / (tau * SR))


def kick():
    n = int(0.45 * SR)
    t = np.arange(n) / SR
    f = 46 + 110 * np.exp(-t / 0.035)
    ph = 2 * np.pi * np.cumsum(f) / SR
    x = np.sin(ph) * env(n, 0.16) + 0.25 * np.sin(ph * 2) * env(n, 0.02)
    x[:60] += rng.standard_normal(60) * 0.25 * np.linspace(1, 0, 60)
    return np.tanh(x * 1.6) * 0.9


def bandnoise(n, lo, hi):
    x = np.fft.rfft(rng.standard_normal(n))
    fr = np.fft.rfftfreq(n, 1 / SR)
    x[(fr < lo) | (fr > hi)] = 0
    y = np.fft.irfft(x, n)
    return y / (np.abs(y).max() + 1e-9)


def clap():
    n = int(0.35 * SR)
    noise = bandnoise(n, 900, 5000)
    e = np.zeros(n)
    for d in (0, 0.011, 0.022):
        i = int(d * SR)
        e[i:] += env(n - i, 0.006 if d < 0.02 else 0.12)
    return noise * np.clip(e, 0, 1) * 0.7


def hat(open_):
    n = int((0.32 if open_ else 0.06) * SR)
    return bandnoise(n, 7000, 16000) * env(n, 0.09 if open_ else 0.012) * (0.32 if open_ else 0.22)


K, C, HC, HO = kick(), clap(), hat(False), hat(True)
drums = np.zeros((N, 2), np.float32)
DRUMS808 = os.environ.get("DRUMS808") == "1"                 # the drums from URANUS 16's own 808
GM = {id(K): 36, id(C): 39, id(HC): 42, id(HO): 46}
d808 = Part(PATCH["BASS"], dict(LEVEL=0))


def hit(sample, bar, beat, gain=1.0, pan=0.0):
    if DRUMS808:
        d808.ev.append((int((bar * BAR + beat * BEAT) * SR), "D", GM[id(sample)], max(1, min(127, int(gain * 127)))))
        return
    i = int((bar * BAR + beat * BEAT) * SR)
    j = min(N, i + len(sample))
    drums[i:j, 0] += sample[:j - i] * gain * (1 - pan)
    drums[i:j, 1] += sample[:j - i] * gain * (1 + pan)


for bar in range(TOTAL_BARS):
    sec = [s for s, _ in FORM if starts[s] <= bar < starts[s] + dict(FORM)[s]][0]
    if sec == "break":
        for beat in (0, 2):
            hit(C, bar, beat + 1, 0.5)
        continue
    last = bar == TOTAL_BARS - 1
    for beat in range(4):
        if sec != "intro" or bar >= 2:
            hit(K, bar, beat, 1.0)
        if last:
            break
        if beat in (1, 3) and sec != "intro":
            hit(C, bar, beat, 0.9, 0.1)
        hit(HO, bar, beat + 0.5, 0.9 if sec != "intro" else 0.5, -0.25)
        for s in (0, 0.25, 0.75):
            if sec in ("hook", "hook2", "verse"):
                hit(HC, bar, beat + s, 0.6 if s == 0 else 0.4, 0.3)

if DRUMS808:
    for sec in ("verse", "hook", "hook2"):                   # 808 cowbell on the last bar before each big part
        for beat in (2.5, 3, 3.5):
            d808.ev.append((int(((starts[sec] - 1) * BAR + beat * BEAT) * SR), "D", 56, 100))
    for bar in range(starts["hook2"], starts["hook2"] + 8):  # and rim shots through the last hook
        for beat in (1.75, 3.5):
            d808.ev.append((int((bar * BAR + beat * BEAT) * SR), "D", 37, 90))
    print("rendering 808", flush=True)
    drums = d808.render("drums808") * float(os.environ.get("DRUM_GAIN", "1.15"))

# ---------------------------------------------------------------- the mix
def delay(x, beats, fb, mix, pingpong=True):     # a dotted-eighth echo, as on every italo lead
    d = int(beats * BEAT * SR)
    y = np.zeros_like(x)
    buf = x.copy()
    for k in range(1, 6):
        g = mix * fb ** (k - 1)
        sh = np.zeros_like(x)
        sh[d * k:] = buf[:-d * k] if d * k < len(x) else 0
        if pingpong and k % 2:
            sh = sh[:, ::-1]
        y += sh * g
    return y


tracks["lead"] = tracks["lead"] + delay(tracks["lead"], 0.75, 0.45, 0.35)
tracks["bells"] = tracks["bells"] + delay(tracks["bells"], 0.75, 0.5, 0.4)
mix = sum(tracks.values()) + drums * 0.85

# a gentle duck of the pad and arp under the kick: the pump of a compressor of the day
kick_env = np.zeros(N)
for bar in range(TOTAL_BARS):
    for beat in range(4):
        i = int((bar * BAR + beat * BEAT) * SR)
        n = min(N - i, int(0.25 * SR))
        if n > 0:
            kick_env[i:i + n] = np.maximum(kick_env[i:i + n], env(n, 0.08))
mix -= (tracks["pad"] + tracks["arp"]) * (0.35 * kick_env)[:, None]

# fade the tail, master it
tail = int(2.5 * SR)
mix[-tail:] *= np.linspace(1, 0, tail)[:, None]
peak = np.abs(mix).max()
mix = np.tanh(mix / peak * 1.25) / np.tanh(1.25) * 0.93
wavfile.write(sys.argv[1], SR, (mix * 32767).astype(np.int16))
print(f"{TOTAL_BARS} bars, {len(mix) / SR:.1f} s")
