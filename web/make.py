#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""site/index.html: web/template.html with the compiled synth, the fonts and the list's groups put in (one file)."""
import base64, json, re
from pathlib import Path
R = Path(__file__).resolve().parent.parent
b64 = lambda p: base64.b64encode((R / p).read_bytes()).decode()
S = (R / "modules/uranus88/jp_presets.h").read_text()
NF = re.search(r"JP_FACTORY (\d+)u", S)[1]
groups = re.search(r"/\* (1 CLASSICS.*?) \*/", S)[1]
groups = [[int(a), {"CLASSICS": "Classics", "80S": "80s", "KEYS & BELLS": "Keys & bells"}.get(n, n.capitalize())]
          for a, n in (g.split(" ", 1) for g in groups.split(", "))]
C = (R / "modules/uranus88/uranus88.c").read_text(); H = (R / "modules/uranus88/jp_params.h").read_text()
FONTS = {"__MICHROMA__": b64("web/fonts/michroma-latin-400-normal.woff2"), "__BARLOW400__": b64("web/fonts/barlow-condensed-latin-400-normal.woff2"),
         "__BARLOW600__": b64("web/fonts/barlow-condensed-latin-600-normal.woff2"), "__WASM__": b64("build/uranus88.wasm"), "__GROUPS__": json.dumps(groups), "__NF__": NF}


def page(src, dst, more):
    t = (R / src).read_text()
    for k, v in {**FONTS, **more}.items():
        assert k in t, k
        t = t.replace(k, v)
    (R / dst).write_text(t)
    print(dst, len(t) // 1024, "KB")


page("web/template.html", "site/index.html", {"__CHEATLINK__": '<a href="editor.html">Sound editor</a>. ' + ('<a href="cheatsheet.html">Cheat sheet</a>. ' if (R / "site/cheatsheet.html").exists() else "")})

# the editor's panel: every page's controls that belong to a sound, in the firmware's own order, with its names and CCs
names = {m[1]: re.findall(r'"([^"]*)"', m[2]) for m in re.finditer(r"static const char \*const (N_\w+)\[[^\]]*\] = \{(.*?)\};", C, re.S)}
params = re.findall(r"\bP_\w+", re.sub(r"/\*.*?\*/", "", H[H.index("enum {"):H.index("NP\n")], flags=re.S))
blk = C[C.index("P_CC[NP] = {") + 12:]
cc = [int(x) for x in re.findall(r"\b\d+(?=,)", re.sub(r"/\*.*?\*/", "", blk[:blk.index("};")]))]
assert len(params) == len(cc), (len(params), len(cc))
par, secs, neu = {}, [], params.index("P_PW2")     # (from there on: new in 1.1)
for pg, m in enumerate(re.finditer(r'\{"([^"]+)", CO_(\w+), \{(.*?)\}\}\}', C[C.index("PAGES[NPAGES] = {"):C.index("enum { PG_VCO1")], re.S)):
    ix = []
    for g, p, mx, kind, label, nm in re.findall(r'\{(\d), ([^,]+), ([^,]+), (K_\w+), "([^"]*)", (\w+)', m[3] + "}"):
        if g != "0":
            continue
        i = params.index(p); ix.append(i)
        par[i] = {"id": p[2:], "cc": cc[i], "max": int(mx), "kind": kind, "label": label, **({"names": names[nm]} if kind == "K_ENUM" else {}), **({"neu": 1} if i >= neu else {})}
    for s in secs:                              # a value that an older page has too is drawn on the new one
        s["ix"] = [i for i in s["ix"] if i not in ix]
    if ix:
        secs.append({"title": re.sub(r"\s+", " ", m[1]), "color": m[2].lower(), "ix": ix, "pg": pg})
for t, after in (("PULSE WIDTH", "VCO-2"), ("ENV-3", "ENV-2 (VCA)"), ("FLANGER", "CHORUS")):         # the new pages are last in the firmware: here where their button has them
    s = secs.pop(next(i for i, s in enumerate(secs) if s["title"] == t)); secs.insert(1 + next(i for i, s in enumerate(secs) if s["title"] == after), s)
assert sorted(par) == list(range(len(params))), "a value without a knob"
bank = (R / "web/fm1bank.js").read_text()
assert all(re.search(rf"#define {m} (0x\w+)u", C)[1] in bank for m in ("LIB_MAGIC", "ST_MAGIC")), "fm1bank.js: KINDS lacks a bank the firmware saves"
page("web/editor.html", "site/editor.html", {"__SECS__": json.dumps(secs), "__PAR__": json.dumps([par[i] for i in range(len(params))]), "__CHORD__": json.dumps(names["N_CHORD"]), "__FM1BANK__": bank.rstrip()})
