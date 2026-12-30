#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Balance the levels of the factory sounds: render them with the test host, measure the loudest 100 ms of each and
move LEVEL (only that) toward a target, a few rounds; writes LEVELS in classic_sounds.py."""
import importlib, re, subprocess, sys
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools"))
sys.dont_write_bytecode = True


def load():
    for n in ("classic_sounds", "make_presets"):
        sys.modules.pop(n, None)
    importlib.invalidate_caches()
    return importlib.import_module("make_presets")


def measure():
    subprocess.run([sys.executable, "-B", str(ROOT / "tools/make_presets.py")], check=True)
    subprocess.run(["cc", "-O2", "-Itests", "-Imodules/uranus88", "tests/host.c", "-o", "build/host_lv", "-lm"],
                   cwd=ROOT, check=True)
    r = subprocess.run([str(ROOT / "build/host_lv"), "newsounds", str(ROOT / "build/lv_all.wav"), "1", "256"], cwd=ROOT,
                       capture_output=True, text=True, check=True)
    d = np.fromfile(str(ROOT / "build/lv_all.wav"), dtype=np.int16, offset=44).astype(np.float32) / 32768
    marks = [(m[1], int(m[2])) for m in re.finditer(r"sound \d+ (.+?) (\d+)\n", r.stderr)] + [("END", len(d))]
    out = {}
    for (n, a), (_, b) in zip(marks, marks[1:]):
        st = d[a:b].reshape(-1, 2).mean(1)
        w = st[:len(st) // 4800 * 4800].reshape(-1, 4800)
        out[n] = (float(20 * np.log10(np.sqrt((w ** 2).mean(1)).max() + 1e-9)),
                  float(20 * np.log10(np.abs(d[a:b]).max() + 1e-9)))
    return out


def main():
    p = ROOT / "tools/classic_sounds.py"
    lev = {n: dict(x) for n, x in load().LEVELS.items()}
    for _ in range(4):
        m = load(); lv = measure(); changed = 0
        for n, d in m.P:
            v = dict(m.INIT, **d); l, pk = lv[n]
            need = min((-19.0 if v["S2"] <= 40 else -16.0) - l, -1.5 - pk)
            if abs(need) < 1.5:
                continue
            x = int(max(30, min(127, round(v["LEVEL"] * 10 ** (need / 40)))))     # LEVEL is squared
            if x != v["LEVEL"]:
                lev[n] = {"LEVEL": x}; changed += 1
        s = p.read_text()
        s = s[:s.index("LEVELS = {")] + "LEVELS = {\n" + "".join(
            f'    "{n}": dict(LEVEL={t["LEVEL"]}),\n' for n, t in lev.items()) + "}\n"
        p.write_text(s)
        if not changed:
            break
    for n, (l, pk) in measure().items():
        print(f"{n:13s} {l:6.1f} pk {pk:5.1f}")


if __name__ == "__main__":
    main()
