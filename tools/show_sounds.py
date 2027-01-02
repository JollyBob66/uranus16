#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A phrase for each of the sounds in new_sounds.py, played by the module's own engine, to listen to.
  cc -O2 -Itests -Imodules/uranus88 tests/song.c -o build/song -lm
  python3 tools/show_sounds.py OUTDIR [level] [NAME ...]     a .wav for each, and a file for the editor's library; level: sets their LEVEL too"""
import json, subprocess, sys
from multiprocessing import Pool
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True
import make_presets as mp

from new_sounds import SHOW
from phrases import heard

SR = 44100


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


def one(n):
    out = Path(sys.argv[1]); raw = out / (n + ".raw")
    d = {"LEVEL": 100, **SHOW[n]}
    assert len(n) <= 12, n
    assert all(k in mp.INIT or k in mp.XORDER for k in d), n
    want = -17.5 if d.get("S2", 110) <= 40 else -15.0 if "BASS" in n or d.get("ASSIGN") else -14.0
    for _ in range(4 if "level" in sys.argv else 1):                       # as level_new.py: only LEVEL, towards the other sounds' loudness
        x = render(n, d, heard(n)[1], raw); l, pk = level(x)
        if "level" not in sys.argv: break
        need = min(want - l, -1.5 - pk)
        if abs(need) < .5: break
        d["LEVEL"] = int(max(30, min(127, round(d.get("LEVEL", 100) * 10 ** (need / 40)))))
    f = np.abs(np.fft.rfft(x.mean(1))) ** 2; fr = np.fft.rfftfreq(len(x), 1 / SR)
    side = np.sqrt(((x[:, 0] - x[:, 1]) ** 2).mean() / ((x[:, 0] + x[:, 1]) ** 2).mean())
    e = np.sqrt((x[:len(x) // 11025 * 11025].reshape(-1, 22050) ** 2).mean(1))
    a = f * ((12194 ** 2 * fr ** 4) / ((fr ** 2 + 20.6 ** 2) * np.sqrt((fr ** 2 + 107.7 ** 2) * (fr ** 2 + 737.9 ** 2)) * (fr ** 2 + 12194 ** 2))) ** 2
    said = (f"{n:13s} LEVEL {d.get('LEVEL', 100):3d} {l:6.1f} pk {pk:5.1f} bright {(a * fr).sum() / a.sum():5.0f} A {10 * np.log10(a.sum() / f.sum()):5.1f} side {side:.2f} dc {x.mean():+.4f} env",
          " ".join(f"{20 * np.log10(v + 1e-6):.0f}" for v in e[::2][:22]))
    raw.unlink(); wav(out / (n.replace(" ", "_") + ".wav"), x)
    return n, d, said


if __name__ == "__main__":
    out = Path(sys.argv[1]); out.mkdir(parents=True, exist_ok=True)
    todo = [n for n in sys.argv[2:] if n != "level"] or list(SHOW)
    with Pool() as pool:
        for n, d, said in pool.imap(one, todo):
            SHOW[n] = d; print(said, flush=True)
    ids = mp.ORDER + mp.XORDER
    full = lambda d: {k: {**mp.INIT, **dict(zip(mp.XORDER, mp.NEW0)), **d}[k] for k in ids}
    (out / "show.json").write_text(json.dumps({n: full(SHOW[n]) for n in todo}, indent=1))
    (out / "URANUS 16 nya ljud.uranus16").write_text(json.dumps({"format": "uranus16-library", "version": 1, "sounds": [
        {"name": n, "values": full(SHOW[n])} for n in todo]}, indent=1))
    if "level" in sys.argv and todo == list(SHOW):
        p = ROOT / "tools/new_sounds.py"; t = p.read_text(); a = t.index("LEVEL = {"); b = t.index("}", a) + 1
        import textwrap
        p.write_text(t[:a] + "LEVEL = {" + "\n         ".join(textwrap.wrap(", ".join(f'"{n}":~{SHOW[n]["LEVEL"]}'.replace(" ", "~") for n in SHOW), 130)).replace("~", " ") + "}" + t[b:])
