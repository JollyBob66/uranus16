#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""modules/uranus88/jp_splash.h, the picture at start, from docs/splash.png (square; needs Pillow). The build runs it."""
from pathlib import Path
from PIL import Image
R = Path(__file__).resolve().parent.parent
im = Image.open(R / "docs/splash.png").convert("RGB").resize((240, 240), Image.LANCZOS).quantize(256, dither=Image.Dither.FLOYDSTEINBERG)
p = (im.getpalette() + [0] * 768)[:768]
pal = [(p[3 * i] >> 3) << 11 | (p[3 * i + 1] >> 2) << 5 | p[3 * i + 2] >> 3 for i in range(256)]
d = im.tobytes()
rows = lambda v, f, n: ",\n".join("    " + ", ".join(f % x for x in v[i:i + n]) for i in range(0, len(v), n))
(R / "modules/uranus88/jp_splash.h").write_text(
    "/* SPDX-License-Identifier: GPL-3.0-only */\n/* made by tools/splash.py from docs/splash.png */\n#define JP_SPLASH 1\n"
    f"static const uint16_t SPLASH_PAL[256] = {{\n{rows(pal, '0x%04X', 16)}}};\nstatic const uint8_t SPLASH[57600] = {{\n{rows(d, '%d', 40)}}};\n")
print("jp_splash.h: 240 x 240, 256 colours")
