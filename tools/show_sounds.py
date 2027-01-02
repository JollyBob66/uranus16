#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A phrase for each of the sounds in new_sounds.py, played by the module's own engine, to listen to.
  cc -O2 -Itests -Imodules/uranus88 tests/song.c -o build/song -lm
  python3 tools/show_sounds.py OUTDIR [level] [NAME ...]     a .wav for each, and a file for the editor's library; level: sets their LEVEL too"""
import json, subprocess, sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True
import make_presets as mp

from new_sounds import SHOW

SR = 44100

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
    "JUMP START": chords([(0, 1.4, [57, 60, 64, 69]), (1.5, 1.4, [57, 60, 64, 71]), (3, .9, [57, 60, 64, 72]), (4, 1.4, [53, 57, 60, 69]),
                          (5.5, 1.4, [53, 57, 60, 67]), (7, .9, [53, 57, 60, 65]), (8, 1.4, [55, 59, 62, 67]), (9.5, 1.4, [55, 59, 62, 69]),
                          (11, .9, [55, 59, 62, 71]), (12, 3.6, [57, 60, 64, 72, 76])], 104),
    "FINAL FLIGHT": chords([(0, .4, [50, 57, 62, 66]), (.75, .4, [50, 57, 62, 66]), (1.5, 2.2, [50, 57, 64, 67]), (4, .4, [47, 54, 62, 66]),
                           (4.75, .4, [47, 54, 62, 66]), (5.5, 2.2, [43, 55, 62, 71]), (8, 1.8, [45, 57, 64, 69]), (10, 4, [50, 57, 62, 66, 74])], 112),
    "LEATHER BASS": line("45_2 . 45 57! . 45 48 50_2 . 50 62! . 53 52 41_2 . 41 53! . 41 48 43_3 . 45_5", .5, .8, 104),
    "MUNICH DISCO": line(" ".join(["45 45 57! 45 45 57 45! 57", "41 41 53! 41 41 53 41! 53", "48 48 60! 48 48 60 48! 60", "43 43 55! 43 43 55 59! 55"]) + " 45_4", .5, .6, 98),
    "TOKYO GLASS": line("76 83 88! 81 . 79 83_2 76 81 86! 79 . 78 81_2", .5, .9, 96) + chords([(8, 4, [57, 64, 72, 79, 83, 88])], 98),
    "POWER BALLAD": chords([(0, 2.8, [41, 57, 60, 64]), (1.5, 1, [67]), (3, 1, [72]), (4, 2.8, [40, 55, 59, 62]), (5.5, 1, [67]), (7, 1, [71]),
                          (8, 2.8, [38, 53, 57, 60]), (9.5, 1, [64]), (11, 1, [69]), (12, 4, [43, 53, 57, 60, 64])], 88),
    "LYON LASER": line("69_3 72 76_4 74_2 72 71 69_2 64_2 67_3 69 72_2 71 67 69_8", .5, .98, 100),
    "WIEN STRINGS": chords([(0, 3.9, [45, 57, 64, 67, 72]), (4, 3.9, [41, 57, 64, 69, 72]), (8, 3.9, [48, 55, 64, 67, 74]), (12, 4, [43, 55, 62, 67, 71])], 92),
    "MERSEY CHOIR": chords([(0, 3.9, [48, 55, 64, 72]), (4, 3.9, [50, 57, 65, 69]), (8, 3.9, [52, 55, 64, 71]), (12, 4, [53, 57, 60, 69, 72])], 92),
    "MIAMI NIGHTS": line("57 64 69! 72 76 72 69! 64 53 60 65! 69 72 69 65! 60 55 62 67! 71 74 71 67! 62 57 64 69! 72 76_4", .25, .7, 94) +
                   line("57 64 69! 72 76 72 69! 64 53 60 65! 69 72 69 65! 60 55 62 67! 71 74 71 67! 79 81_4", .25, .7, 94, 8),
    "BLADE CITY": chords([(0, 3.4, [50]), (4, 3.4, [46]), (8, 5.5, [48])], 120),
    "BASILDON SEQ": line("45! . 45 57 . 45 52! . 45 . 45 57 55! . 52 . 41! . 41 53 . 41 48! . 43 . 43 55 50! . 47 .", .25, .7, 98) + line("45! . 45 57 . 45 52! . 45 . 45 57 55! . 60 . 41! . 41 53 . 41 48! . 43 . 43 55 50! . 59 . 57_2", .25, .7, 98, 8),
    "ENOUGH PLUCK": line("69! 76 81 76 72! 76 84 76 67! 74 79 74 71! 74 83 74 65! 72 77 72 69! 72 81 72 64! 71 76 71 68! 71 80 83 81_4", .25, .7, 96) +
                 chords([(0, .2, [57]), (1, .2, [57]), (2, .2, [55]), (3, .2, [55]), (4, .2, [53]), (5, .2, [53]), (6, .2, [52]), (7, .2, [52])], 90),
    "DUSSELDORF": line("48 48 48 55! 48 48 46 43! 48 48 48 55! 58 55 51 50! 44 44 44 51! 44 44 48 51! 46 46 46 53! 46 50 53 47! 48_4", .5, .55, 100),
    "ROBOT CHOIR": chords([(0, .9, [57, 64]), (1, .4, [57, 64]), (1.5, 1.3, [60, 67]), (3, .9, [59, 66]), (4, .9, [53, 60]), (5, .4, [53, 60]),
                           (5.5, 1.3, [57, 64]), (7, .9, [55, 62]), (8, .9, [57, 64, 69]), (9, .4, [57, 64, 69]), (9.5, 1.3, [60, 67, 72]), (11, 3, [57, 64, 69])], 104),
    "MANCHESTER": chords([(0, 3.9, [57, 60, 64, 76]), (4, 1.9, [53, 57, 60, 77]), (6, 1.9, [53, 57, 60, 76]), (8, 3.9, [55, 59, 62, 74]), (12, 1.9, [52, 55, 59, 71]), (14, 3, [57, 60, 64, 72])], 92),
    "MONTREAL 83": line("69! 69 72 76! . 74 72 74! . 71 67 71_2! . 69! 69 72 76! . 79 77 76! . 74 72 71 72 74 69_6", .5, .8, 100),
    "TOY SQUARE": line("72! 76 79 76 77! . 74 . 71! 74 79 74 76! . 72 . 69! 72 77 72 74! . 71 . 67! 71 74 77 76_3", .25, .75, 96) + line("72! 76 79 76 77! . 74 . 71! 74 79 74 76! . 84 83 81! . 77 . 79! 77 74 71 72_4", .25, .75, 96, 8),
    "UPSTAIRS": chords([(0, 1.3, [53, 57, 60, 64]), (1.5, .4, [53, 57, 60, 64]), (2, 1.9, [55, 59, 62, 67]), (4, 1.3, [52, 55, 59, 62]), (5.5, .4, [52, 55, 59, 62]), (6, 1.9, [57, 60, 64, 67]),
                           (8, 1.3, [50, 57, 60, 65]), (9.5, .4, [50, 57, 60, 65]), (10, 1.9, [55, 59, 62, 65]), (12, 4, [48, 55, 59, 64])], 92),
    "HAMBURG NITE": chords([(b + o, .2, c) for o, c in ((0, [57, 60, 64]), (4, [53, 57, 60]), (8, [60, 64, 67]), (12, [55, 59, 62])) for b in (0, .75, 1.5, 2.5, 3.25)], 104),
    "PLASTIC LEAD": line("64! . 64 67 69! . 67 64 62! . 62 64 60_3! . 64! . 64 67 69! . 72 71 69! 67 64 62 64_6", .5, .8, 100),
    "POCKET BLIP": line("76! . 76 79 81! . 79 . 76 . 72 74 76_2! . 74! . 74 77 79! . 77 . 74 . 71 72 74_2! . 72! 76 79 84 83! 79 76 72 71! 74 79 83 81_4!", .25, .6, 96),
    "BERLIN METAL": line("69! 72 76 . 74! 71 . 67 65! 69 72 . 71! 67 . 74 72! 76 81 . 79! 76 . 72 69_6!", .5, .9, 98),
    "CAR STRINGS": chords([(0, 3.8, [50, 62, 69, 74]), (4, 3.8, [46, 62, 65, 74]), (8, 3.8, [48, 60, 67, 76]), (12, 4, [45, 57, 64, 73])], 96),
    "OSLO RIFF": line("78! 78 74 . 71 . 73! . 76 78 . 81! 80 76 . 73 74! 74 71 . 69 . 71! . 74 76 . 78! 76 74 73 71", .25, .7, 98) + line("78! 78 74 . 71 . 73! . 76 78 . 81! 80 76 . 73 74! 74 76 . 78 . 79! . 78 76 . 74! 71_4", .25, .7, 98, 8),
    "BEVERLY LEAD": line("62! . 62 65 . 67! . 62 60 62 . . 57! 60 62 . 62! . 62 65 . 69! . 67 65 67 65 62 60! 57 60 62_5!", .25, .75, 102) + line("62! . 65 . 70! 69 . 65 67_3! . 62 60 62_4!", .25, .75, 102, 9.5),
}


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
    todo = [n for n in sys.argv[2:] if n != "level"] or list(SHOW)
    for n in todo:
        d = {"LEVEL": 100, **SHOW[n]}
        assert len(n) <= 12, n
        assert all(k in mp.INIT or k in mp.XORDER for k in d), n
        want = -17.5 if d.get("S2", 110) <= 40 else -15.0 if "BASS" in n or d.get("ASSIGN") else -14.0
        for _ in range(4 if "level" in sys.argv else 1):                       # as level_new.py: only LEVEL, towards the other sounds' loudness
            x = render(n, d, PHRASE[n], out / "x.raw"); l, pk = level(x)
            if "level" not in sys.argv: break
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
    if "level" in sys.argv and todo == list(SHOW):
        p = ROOT / "tools/new_sounds.py"; t = p.read_text(); a = t.index("LEVEL = {"); b = t.index("}", a) + 1
        import textwrap
        p.write_text(t[:a] + "LEVEL = {" + "\n         ".join(textwrap.wrap(", ".join(f'"{n}":~{SHOW[n]["LEVEL"]}'.replace(" ", "~") for n in SHOW), 130)).replace("~", " ") + "}" + t[b:])
