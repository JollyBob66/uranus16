#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/drums.svg, the factory drum patterns as the manuals show them, from modules/uranus88/jp_drums.h.
   tools/patterns.py          writes it
   tools/patterns.py --check  says whether it is what the firmware has"""
import pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "docs" / "drums.svg"
INST = ["BD", "SD", "LT", "CP", "RS", "CB", "CH", "OH", "AC"]
COLOR = ["#d63828", "#f0b22c", "#2aa054", "#3c78dc"]        # four steps of each, as on the FM-1's screen
STEP, ROW, W, H = 41, 38, 760, 440


def patterns():
    s = (ROOT / "modules" / "uranus88" / "jp_drums.h").read_text()
    s = s[s.index("DR_FACTORY[DR_PATTERNS]"):s.index("DR_KIT0")]
    p = [(re.findall(r'"([x.]{16})"', rows), n, name) for rows, n, name in
         re.findall(r'\{((?:"[x.]{16}",?\s*){9})\},?\s*/\*\s*(\d) ([^*]+?)\s*\*/', s)]
    assert len(p) == 8, "eight patterns of nine rows, each with its number and name after it"
    return p


def svg():
    o = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {2 * W + 20} {4 * H + 10}" font-family="Helvetica, Arial, sans-serif" font-weight="bold">',
         "<title>URANUS 16: the eight drum patterns as they come</title>",
         f'<defs><pattern id="g" width="{STEP}" height="{ROW}" patternUnits="userSpaceOnUse"><rect width="34" height="30" rx="4" fill="#34353a"/></pattern></defs>',
         '<rect width="100%" height="100%" fill="#1e1f22"/>']
    for i, (rows, n, name) in enumerate(patterns()):
        o.append(f'<g transform="translate({20 + i % 2 * W} {16 + i // 2 * H})">')
        o.append(f'<text y="22" font-size="26" fill="#f0ece1">{n}  {"START" if name == "a start" else name}</text>')
        o.append('<g font-size="15" fill="#aaa9a5" text-anchor="middle">' + "".join(f'<text x="{79 + k * STEP}" y="56">{k + 1}</text>' for k in range(16)) + "</g>")
        o.append('<g font-size="20">' + "".join(f'<text y="{88 + r * ROW}" fill="{"#f0ece1" if "x" in row else "#6a6a6e"}">{INST[r]}</text>' for r, row in enumerate(rows)) + "</g>")
        o.append(f'<g transform="translate(62 66)"><rect width="{16 * STEP}" height="{9 * ROW}" fill="url(#g)"/>')
        for c in range(4):
            d = "".join(f"M{k * STEP} {r * ROW}h34v30h-34z" for r, row in enumerate(rows) for k in range(c * 4, c * 4 + 4) if row[k] == "x")
            if d:
                o.append(f'<path fill="{COLOR[c]}" d="{d}"/>')
        o.append("</g></g>")
    return "\n".join(o + ["</svg>"]) + "\n"


if __name__ == "__main__":
    if "--check" in sys.argv:
        ok = OUT.exists() and OUT.read_text() == svg()
        print("drums.svg ok" if ok else "docs/drums.svg is not what the firmware has: run tools/patterns.py")
        sys.exit(not ok)
    OUT.write_text(svg())
    print(OUT.relative_to(ROOT), OUT.stat().st_size, "bytes")
