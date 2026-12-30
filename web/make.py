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
t = (R / "web/template.html").read_text()
for k, v in {"__MICHROMA__": b64("web/fonts/michroma-latin-400-normal.woff2"), "__BARLOW400__": b64("web/fonts/barlow-condensed-latin-400-normal.woff2"),
             "__BARLOW600__": b64("web/fonts/barlow-condensed-latin-600-normal.woff2"), "__WASM__": b64("build/uranus88.wasm"),
             "__GROUPS__": json.dumps(groups), "__NF__": NF,
             "__CHEATLINK__": '<a href="cheatsheet.html">Cheat sheet</a>. ' if (R / "site/cheatsheet.html").exists() else ""}.items():
    assert k in t, k
    t = t.replace(k, v)
(R / "site/index.html").write_text(t)
print("site/index.html", len(t) // 1024, "KB")
