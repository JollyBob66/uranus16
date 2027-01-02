#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SHOW: a proposal of new factory sounds, and a phrase for each, played by the module's own engine. Nothing here is in the firmware yet.
  cc -O2 -Itests -Imodules/uranus88 tests/song.c -o build/song -lm
  python3 tools/show_sounds.py OUTDIR [NAME ...]     a .wav for each, and a file for the editor's library"""
import json, subprocess, sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True
import make_presets as mp

SR, TRI, SAW, PULSE, SQR, SIN, NOISE = 44100, 0, 1, 2, 3, 0, 3
R32, R16, R8, R4, R2, UP5 = 1, 2, 3, 4, 5, 7
DUO = mp.DUO

SHOW = {
    # a slow filter that opens over a wide, detuned chord: what a big polysynth is for
    "URANUS RISE": dict(DUO, V2FINE=73, HPF=14, CUTOFF=34, RES=46, ENVMOD=84, A1=99, D1=108, S1=46, R1=100, A2=58, D2=90, S2=124, R2=101,
                        LFOVCO=12, LFORATE=84, LFODELAY=84, VCFLFO=8, CHMODE=3, CHMIX=92, VCAVEL=45, VCFVEL=20, ANALOG=72, REVSEND=62, DLYSEND=30),
    # two voices a key, bright and wide
    "SUPER SAWS": dict(DUO, V2FINE=75, VDEPTH=70, HPF=30, CUTOFF=106, RES=10, ENVMOD=26, D1=82, S1=50, R1=66, A2=4, D2=80, S2=118, R2=72,
                       CHMODE=1, CHMIX=70, VCAVEL=70, VCFVEL=40, KEYFLW=80, ANALOG=80, REVSEND=42, DLYSEND=34),
    # ENV-3 scoops the pitch into the note, as a brass section does
    "SKYLINE BRS": dict(DUO, V2RANGE=R8, V2FINE=72, CUTOFF=56, RES=14, ENVMOD=60, A1=46, D1=88, S1=58, R1=68, A2=18, D2=80, S2=118, R2=70,
                        ENVVCO=18, MODDEST=2, A3=1, D3=64, S3=0, R3=50, CHMODE=1, CHMIX=72, VCAVEL=90, VCFVEL=75, KEYFLW=70, ANALOG=70, REVSEND=44),
    "TITAN BASS": dict(V1WAVE=SAW, V1RANGE=R16, V2WAVE=PULSE, V2RANGE=R16, V2FINE=70, PW=36, MIX1=112, MIX2=104, CUTOFF=58, RES=34, ENVMOD=52,
                       D1=74, S1=22, R1=44, D2=80, S2=110, R2=44, ASSIGN=6, VDEPTH=54, KEYFLW=70, VCAVEL=60, VCFVEL=70, ANALOG=60),
    "NEON RUNNER": dict(V1WAVE=SAW, V1RANGE=R16, V2WAVE=SAW, V2RANGE=R16, V2FINE=70, MIX1=127, MIX2=116, CUTOFF=58, RES=50, ENVMOD=58, D1=66,
                        S1=8, R1=46, D2=74, S2=62, R2=46, KEYFLW=84, VCAVEL=70, VCFVEL=75, ANALOG=50, CHMODE=1, CHMIX=34, DLYSEND=30),
    # ENV-3 narrows the pulse while the note rings
    "GLASS CITY": dict(V1WAVE=TRI, V2WAVE=SIN, V2RANGE=R2, V2FINE=67, XMOD=50, MIX1=104, MIX2=58, HPF=34, CUTOFF=104, RES=10, ENVMOD=16,
                       D1=88, S1=0, R1=84, D2=101, S2=0, R2=98, ENVKF=50, KEYFLW=80, CHMODE=3, CHMIX=80, VCAVEL=105, VCFVEL=55, REVSEND=62,
                       DLYSEND=66),
    "DREAM KEYS": dict(V1WAVE=PULSE, V2WAVE=SIN, V2RANGE=R4, V2FINE=66, PW=74, PWMSRC=1, LFORATE=50, MIX1=96, MIX2=78, HPF=12, CUTOFF=72,
                       RES=12, ENVMOD=40, D1=88, S1=16, R1=78, D2=101, S2=34, R2=80, ENVKF=40, KEYFLW=80, CHMODE=2, CHMIX=82, VCAVEL=105,
                       VCFVEL=80, ANALOG=60, REVSEND=46),
    "STARGAZER": dict(V1WAVE=SAW, V2WAVE=PULSE, PW=46, V2RANGE=R8, V2FINE=71, MIX1=108, MIX2=78, CUTOFF=72, RES=30, ENVMOD=34, A1=20, D1=88,
                      S1=48, R1=70, A2=12, D2=80, S2=120, R2=70, ASSIGN=3, VDEPTH=26, PORTA=44, LFOVCO=28, LFODELAY=86, LFORATE=95, WHEEL=70,
                      VCAVEL=75, VCFVEL=55, KEYFLW=80, REVSEND=54, DLYSEND=78),
    # the string machine through a PHASER
    "SILVER STRGS": dict(DUO, V2RANGE=R4, V2FINE=69, MIX1=106, MIX2=74, HPF=46, CUTOFF=90, RES=4, ENVMOD=8, A1=70, D1=90, S1=90, R1=90,
                         A2=66, D2=90, S2=122, R2=92, CHMODE=3, CHMIX=78, VCAVEL=50, VCFVEL=20, ANALOG=70, REVSEND=54, FLMODE=2, FLRATE=22,
                         FLDEPTH=100, FLFB=98),
    # a resonant, hollow choir: both pulses move, each its own way
    "HEAVEN CHOIR": dict(V1WAVE=PULSE, V2WAVE=PULSE, PW=78, PWMSRC=1, PWM2=1, PW2=96, V2FINE=72, LFORATE=58, MIX1=96, MIX2=96, HPF=58,
                         CUTOFF=68, RES=82, ENVMOD=12, KEYFLW=26, A1=84, D1=96, S1=80, R1=96, A2=80, D2=90, S2=122, R2=99, LFOVCO=8,
                         LFODELAY=60, CHMODE=3, CHMIX=92, VCAVEL=40, VCFVEL=15, ANALOG=90, REVSEND=74),
    "ORBIT PLUCK": dict(V1WAVE=PULSE, PW=40, V2WAVE=SAW, V2RANGE=R4, V2FINE=67, MIX1=104, MIX2=72, HPF=18, CUTOFF=44, RES=50, ENVMOD=64,
                        D1=72, S1=0, R1=68, D2=84, S2=0, R2=80, KEYFLW=90, CHMODE=1, CHMIX=62, VCAVEL=85, VCFVEL=75, REVSEND=42, DLYSEND=84),
    # one key: the film trailer's low brass
    "DARK TITAN": dict(DUO, V1RANGE=R16, V2RANGE=R8, V2FINE=68, MIX1=112, MIX2=84, ASSIGN=2, VDEPTH=52, CUTOFF=44, RES=24, ENVMOD=54,
                       A1=72, D1=100, S1=40, R1=90, A2=30, D2=94, S2=112, R2=94, LFORATE=90, KEYFLW=50, VCAVEL=70, VCFVEL=75, ANALOG=100,
                       REVSEND=66),
}

# ---- a phrase each (120 BPM, a beat = 0.5 s): (beat, length, notes, velocity). Our own.
def chords(rows, v=92):
    return [(b, n, c, v) for b, n, c in rows]


def line(s, step=0.5, gate=0.85, v=100, at=0.0):
    """'57 60 . 64_2': notes each STEP beats, . a rest, _n so many steps, ! louder"""
    out, t = [], at
    for w in s.split():
        loud = w.endswith("!"); w = w.rstrip("!"); w, _, k = w.partition("_"); k = float(k or 1)
        if w != ".":
            out.append((t, step * k * gate if k == 1 else step * k * 0.96, [int(x) for x in w.split("+")], min(127, v + 22 * loud)))
        t += step * k
    return out


PHRASE = {
    "URANUS RISE": chords([(0, 7.6, [38, 50, 57, 62, 65, 69]), (8, 7.8, [34, 46, 58, 62, 65, 72])], 96),
    "SUPER SAWS": chords([(0, 1.4, [57, 60, 64, 69]), (1.5, 1.4, [57, 60, 64, 71]), (3, .9, [57, 60, 64, 72]), (4, 1.4, [53, 57, 60, 69]),
                          (5.5, 1.4, [53, 57, 60, 67]), (7, .9, [53, 57, 60, 65]), (8, 1.4, [55, 59, 62, 67]), (9.5, 1.4, [55, 59, 62, 69]),
                          (11, .9, [55, 59, 62, 71]), (12, 3.6, [57, 60, 64, 72, 76])], 104),
    "SKYLINE BRS": chords([(0, .4, [50, 57, 62, 66]), (.75, .4, [50, 57, 62, 66]), (1.5, 2.2, [50, 57, 64, 67]), (4, .4, [47, 54, 62, 66]),
                           (4.75, .4, [47, 54, 62, 66]), (5.5, 2.2, [43, 55, 62, 71]), (8, 1.8, [45, 57, 64, 69]), (10, 4, [50, 57, 62, 66, 74])], 112),
    "TITAN BASS": line("45_2 . 45 57! . 45 48 50_2 . 50 62! . 53 52 41_2 . 41 53! . 41 48 43_3 . 45_5", .5, .8, 104),
    "NEON RUNNER": line(" ".join(["45 45 57! 45 45 57 45! 57", "41 41 53! 41 41 53 41! 53", "48 48 60! 48 48 60 48! 60", "43 43 55! 43 43 55 59! 55"]) + " 45_4", .5, .6, 98),
    "GLASS CITY": line("76 83 88! 81 . 79 83_2 76 81 86! 79 . 78 81_2", .5, .9, 96) + chords([(8, 4, [57, 64, 72, 79, 83, 88])], 98),
    "DREAM KEYS": chords([(0, 2.8, [41, 57, 60, 64]), (1.5, 1, [67]), (3, 1, [72]), (4, 2.8, [40, 55, 59, 62]), (5.5, 1, [67]), (7, 1, [71]),
                          (8, 2.8, [38, 53, 57, 60]), (9.5, 1, [64]), (11, 1, [69]), (12, 4, [43, 53, 57, 60, 64])], 88),
    "STARGAZER": line("69_3 72 76_4 74_2 72 71 69_2 64_2 67_3 69 72_2 71 67 69_8", .5, .98, 100),
    "SILVER STRGS": chords([(0, 3.9, [45, 57, 64, 67, 72]), (4, 3.9, [41, 57, 64, 69, 72]), (8, 3.9, [48, 55, 64, 67, 74]), (12, 4, [43, 55, 62, 67, 71])], 92),
    "HEAVEN CHOIR": chords([(0, 3.9, [48, 55, 64, 72]), (4, 3.9, [50, 57, 65, 69]), (8, 3.9, [52, 55, 64, 71]), (12, 4, [53, 57, 60, 69, 72])], 92),
    "ORBIT PLUCK": line("57 64 69! 72 76 72 69! 64 53 60 65! 69 72 69 65! 60 55 62 67! 71 74 71 67! 62 57 64 69! 72 76_4", .25, .7, 94) +
                   line("57 64 69! 72 76 72 69! 64 53 60 65! 69 72 69 65! 60 55 62 67! 71 74 71 67! 79 81_4", .25, .7, 94, 8),
    "DARK TITAN": chords([(0, 3.4, [50]), (4, 3.4, [46]), (8, 5.5, [48])], 120),
}


# ---- the proposed list: whoever turns PRESETS from 1 and up hears another kind of sound each time. The rest after them, by kind.
FRONT = """URANUS RISE|NEON RUNNER|GLASS CITY|SKYLINE BRS|STARGAZER|ORBIT PLUCK|SILVER STRGS|TITAN BASS
SUPER SAWS|DREAM KEYS|SYNC LEAD|HEAVEN CHOIR|ITALO BASS|ARP PLUCK|HERO BRASS|DARK TITAN
POLY SWEEP|ACID URANUS|MELLOW EP|FAT FIFTHS|RIPPER LEAD|CHIME|JET STRINGS|BASS EIGHT
NEW ROMANTIC|PHASE PIANO|ARENA BRASS|FUSION LEAD|RESO PLUCK|MOVIE TITLES|METAL BASS|DRAWBAR ORG""".replace("\n", "|").split("|")
REST = [n for n, _ in mp.P if n not in FRONT]
assert len(set(FRONT)) == 32 and sorted(FRONT + REST) == sorted([n for n, _ in mp.P] + list(SHOW))


def render(name, d, phrase, tmp, patch=None, bpm=120):
    p = {k: i for i, k in enumerate(mp.ORDER + mp.XORDER)}
    ev = [(0, "P", 200 if patch is None else patch, 0), (0, "G", 8, 3), (0, "G", 2, bpm - 40)]
    if d is not None:
        ev += [(0, "V", p[k], v) for k, v in d.items()]
    beat = 60 / bpm; t0 = 2048
    for b, n, notes, v in phrase:
        for x in notes:
            ev += [(t0 + int(b * beat * SR), "N", x, v), (t0 + int((b + n) * beat * SR), "F", x, 0)]
    end = t0 + int(max(b + n for b, n, _, _ in phrase) * beat * SR) + int(3.2 * SR)
    ev.sort(key=lambda e: (e[0], "PGVFN".index(e[1])))
    subprocess.run([str(ROOT / "build/song"), str(tmp)], check=True,
                   input=("".join(f"{f} {t} {a} {b}\n" for f, t, a, b in ev) + f"{end} E\n").encode())
    x = np.fromfile(tmp, dtype=np.float32).reshape(-1, 2)[t0:]
    return x * np.minimum(1, np.arange(len(x), 0, -1) / (1.0 * SR))[:, None]


def level(x):
    w = x.mean(1); w = w[:len(w) // 4410 * 4410].reshape(-1, 4410)
    return 20 * np.log10(np.sqrt((w ** 2).mean(1)).max() + 1e-9), 20 * np.log10(np.abs(x).max() + 1e-9)


def wav(path, x):
    import wave
    with wave.open(str(path), "wb") as w:
        w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR)
        w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    todo = sys.argv[2:] or list(SHOW)
    for n in todo:
        d = dict(SHOW[n])
        assert len(n) <= 12 and n not in {k for k, _ in mp.P}, n
        assert all(k in mp.INIT or k in mp.XORDER for k in d), n
        want = -17.5 if d.get("S2", 110) <= 40 else -15.0 if "BASS" in n or d.get("ASSIGN") else -14.0
        for _ in range(3):                       # as level_new.py: only LEVEL, towards the other sounds' loudness
            x = render(n, d, PHRASE[n], out / "x.raw"); l, pk = level(x)
            need = min(want - l, -1.5 - pk)
            if abs(need) < .5: break
            d["LEVEL"] = int(max(30, min(127, round(d.get("LEVEL", 100) * 10 ** (need / 40)))))
        SHOW[n] = d
        f = np.abs(np.fft.rfft(x.mean(1))) ** 2; fr = np.fft.rfftfreq(len(x), 1 / SR)
        side = np.sqrt(((x[:, 0] - x[:, 1]) ** 2).mean() / ((x[:, 0] + x[:, 1]) ** 2).mean())
        e = np.sqrt((x[:len(x) // 11025 * 11025].reshape(-1, 22050) ** 2).mean(1))
        a = f * ((12194 ** 2 * fr ** 4) / ((fr ** 2 + 20.6 ** 2) * np.sqrt((fr ** 2 + 107.7 ** 2) * (fr ** 2 + 737.9 ** 2)) * (fr ** 2 + 12194 ** 2))) ** 2
        print(f"{n:13s} LEVEL {d.get('LEVEL', 100):3d} {l:6.1f} pk {pk:5.1f} bright {(a * fr).sum() / a.sum():5.0f} A {10 * np.log10(a.sum() / f.sum()):5.1f} side {side:.2f} dc {x.mean():+.4f} env",
              " ".join(f"{20 * np.log10(v + 1e-6):.0f}" for v in e[::2][:22]))
        wav(out / (n.replace(" ", "_") + ".wav"), x)
    (out / "x.raw").unlink()
    ids = mp.ORDER + mp.XORDER
    full = lambda d: {k: {**mp.INIT, **dict(zip(mp.XORDER, mp.NEW0)), **d}[k] for k in ids}
    (out / "show.json").write_text(json.dumps({n: full(SHOW[n]) for n in todo}, indent=1))
    (out / "URANUS 16 nya ljud.uranus16").write_text(json.dumps({"format": "uranus16-library", "version": 1, "sounds": [
        {"name": n, "values": full(SHOW[n])} for n in todo]}, indent=1))
