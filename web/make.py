#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""site/index.html: web/template.html with the compiled synth, the fonts and the list's groups put in (one file)."""
import base64, json, re
from pathlib import Path
R = Path(__file__).resolve().parent.parent
b64 = lambda p: base64.b64encode((R / p).read_bytes()).decode()
S = (R / "modules/uranus88/jp_presets.h").read_text()
# the two lists of factory sounds: what a browser without saved sounds has, and one that had some before 1.2 (LIST in uranus88.c): headings, how many, names
sounds = [m[1] for m in re.finditer(r'\}, "([^"]+)"\},', S)][:int(re.search(r"JP_FACTORY (\d+)u", S)[1])]
LIST = [int(x) for x in re.findall(r"\d+", re.search(r"LIST\[JP_LIST\] = \{(.*?)\};", S, re.S)[1])]
def groups(which): return [[int(a), {"80S": "80s", "KEYS & BELLS": "Keys & bells", "NEW IN 1.2": "New in 1.2"}.get(n, n.capitalize())]
                           for a, n in (g.split(" ", 1) for g in re.search(which + r" list: (.*?) \*/", S)[1].split(", "))]
LISTS = [{"groups": groups("new"), "names": [sounds[i] for i in LIST]}, {"groups": groups("old"), "names": sounds}]
C = (R / "modules/uranus88/uranus88.c").read_text(); H = (R / "modules/uranus88/jp_params.h").read_text()
FONTS = {"__MICHROMA__": b64("web/fonts/michroma-latin-400-normal.woff2"), "__BARLOW400__": b64("web/fonts/barlow-condensed-latin-400-normal.woff2"),
         "__BARLOW600__": b64("web/fonts/barlow-condensed-latin-600-normal.woff2"), "__WASM__": b64("build/uranus88.wasm"), "__LISTS__": json.dumps(LISTS)}


def page(src, dst, more):
    t = (R / src).read_text()
    for k, v in {**FONTS, **more}.items():
        assert k in t, k
        t = t.replace(k, v)
    (R / dst).write_text(t)
    print(dst, len(t) // 1024, "KB")


page("web/template.html", "site/index.html", {"__SPLASH__": b64("docs/splash.png"), "__CHEATLINK__": '<a href="editor.html">Sound editor</a>. ' + ('<a href="cheatsheet.html">Cheat sheet</a>. ' if (R / "site/cheatsheet.html").exists() else "")})

# the editor's panel: every page's controls that belong to a sound, in the firmware's own order, with its names and CCs
names = {m[1]: re.findall(r'"([^"]*)"', m[2]) for m in re.finditer(r"static const char \*const (N_\w+)\[[^\]]*\] = \{(.*?)\};", C, re.S)}
params = re.findall(r"\bP_\w+", re.sub(r"/\*.*?\*/", "", H[H.index("enum {"):H.index("NP\n")], flags=re.S))
blk = C[C.index("P_CC[NP] = {") + 12:]
cc = [int(x) for x in re.findall(r"\b\d+(?=,)", re.sub(r"/\*.*?\*/", "", blk[:blk.index("};")]))]
assert len(params) == len(cc), (len(params), len(cc))
par, secs, NEU = {}, [], [params.index("P_PW2"), params.index("P_VCFE3")]; neu = lambda i: sum(i >= n for n in NEU)     # (from there on: new in 1.1, in 1.2)
for pg, m in enumerate(re.finditer(r'\{"([^"]+)", CO_(\w+), \{(.*?)\}\}\}', C[C.index("PAGES[NPAGES] = {"):C.index("enum { PG_VCO1")], re.S)):
    ix = []
    for g, p, mx, kind, label, nm in re.findall(r'\{(\d), ([^,]+), ([^,]+), (K_\w+), "([^"]*)", (\w+)', m[3] + "}"):
        if g != "0":
            continue
        i = params.index(p); ix.append(i)
        par[i] = {"id": p[2:], "cc": cc[i], "max": int(mx), "kind": kind, "label": label, **({"names": names[nm]} if kind == "K_ENUM" else {}), **({"neu": neu(i)} if neu(i) else {})}
    for s in secs:                              # a value that an older page has too is drawn on the new one
        s["ix"] = [i for i in s["ix"] if i not in ix]
    if ix:
        secs.append({"title": re.sub(r"\s+", " ", m[1]), "color": m[2].lower(), "ix": ix, "pg": pg})
for t, after in (("PULSE WIDTH", "VCO-2"), ("ENV-3", "ENV-2 (VCA)"), ("FLANGER", "CHORUS")):         # the new pages are last in the firmware: here where their button has them
    s = secs.pop(next(i for i, s in enumerate(secs) if s["title"] == t)); secs.insert(1 + next(i for i, s in enumerate(secs) if s["title"] == after), s)
# a value without a knob of its own: ENV in VCF MODULATION has it for its fourth choice
m = re.search(r"jp_knob_t K_VCFE3 = \{0, P_VCFE3, 1, K_ENUM, \"(\w+)\", (N_\w+)\};", C); i = params.index("P_VCFE3"); par[i] = {"id": "VCFE3", "cc": cc[i], "max": 1, "kind": "K_ENUM", "label": m[1], "names": names[m[2]], "neu": neu(i), "hid": 1}
assert sorted(par) == list(range(len(params))), "a value without a knob"
(R / "site/older-sounds.uranus16").write_bytes((R / "web/older-sounds.uranus16").read_bytes())      # the factory sounds of 1.0 and 1.1, for the library (Open file)
bank = (R / "web/fm1bank.js").read_text()
assert all(re.search(rf"#define {m} (0x\w+)u", C)[1] in bank for m in ("LIB_MAGIC", "ST_MAGIC")), "fm1bank.js: KINDS lacks a bank the firmware saves"
# the drums and the sequence as the FM-1 has them from the start
D = (R / "modules/uranus88/jp_drums.h").read_text(); nums = lambda t: [int(x) for x in re.findall(r"\d+", re.sub(r"/\*.*?\*/", "", t, flags=re.S))]
rows = re.findall(r'"([x.]{16})"', D[D.index("DR_FACTORY["):D.index("DR_KIT0")]); assert len(rows) == 72
drums = [[sum(1 << s for s in range(16) if rows[p * 9 + r][s] == "x") for r in range(9)] for p in range(8)]
seq0 = re.search(r"SEQ0\[JP_STEPS\] = \{(.*?)\};", C, re.S)[1].replace("SEQ_REST", "255").replace("SEQ_TIE", "254"); kit = nums(D[D.index("DR_KIT0[3][DR_N] = {") + 20:].split("};")[0])
G = re.findall(r"\bG_\w+", re.sub(r"/\*.*?\*/", "", H[H.index("G_ARPMODE,"):H.index("NG\n")], flags=re.S)); g0 = [x.strip() for x in re.search(r"G0\[NG\] = \{(.*?)\};", C, re.S)[1].split(",")]
first = [b for p in drums for r in p for b in (r & 255, r >> 8)] + [int(g0[G.index("G_SEQLEN")])] + nums(seq0) + [255] * 16 + kit; assert len(first) == 201
rhythm = (R / "web/rhythm.js").read_text().replace("__DRUMS__", json.dumps(drums)).replace("__RHYTHM0__", json.dumps(first))
page("web/editor.html", "site/editor.html", {"__RHYTHM__": rhythm.rstrip(), "__SECS__": json.dumps(secs), "__PAR__": json.dumps([par[i] for i in range(len(params))]), "__CHORD__": json.dumps(names["N_CHORD"]), "__FM1BANK__": bank.rstrip()})
