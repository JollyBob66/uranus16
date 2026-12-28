#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The battery's reading for URANUS 16, put into fm1-dock's checkout before it is built (build.yml).

    python3 tools/battery.py fm1-dock

fm1-dock hands a module no battery reading, and a module must not take one itself: the key scan owns the FM-1's one
converter (it reads how hard the keys are pressed, 10,000 conversions a second). So the scan does it: the slot it
gives the MASTER knob every 2.2 ms goes to the battery's channel once in 64, about seven times a second. No key loses
a sample. The host's table then ends with a tag and the reading (uranus88.c, batt_read, looks for the tag: a host
without them has no reading and URANUS 16 shows no battery).
Every replacement must match exactly once: with another fm1-dock than the pinned one this stops the build."""
import sys, pathlib

root = pathlib.Path(sys.argv[1]) / "firmware"

def patch(name, *pairs):
    p = root / name
    s = p.read_text()
    for old, new in pairs:
        if s.count(old) != 1:
            sys.exit(f"battery.py: {name}: {s.count(old)} matches for {old.strip().splitlines()[0]!r}")
        s = s.replace(old, new)
    p.write_text(s)

patch("hal/fm1_input.h",
      ("    uint8_t phase;               /* frame phase: 0 PA7, 1 PA8 */\n} fm1_an;\n",
       "    uint8_t phase;               /* frame phase: 0 PA7, 1 PA8 */\n"
       "    uint8_t bdiv, bnow;          /* the battery: the pot's slots counted; the pending conversion is its */\n"
       "    uint16_t batt;               /* its reading x 16, smoothed over about a second; 0 none yet */\n} fm1_an;\n"),
      ("        else {\n            fm1_an.master = (uint16_t)v;\n",
       "        else if (fm1_an.bnow)\n"
       "            fm1_an.batt = (uint16_t)(fm1_an.batt ? (int32_t)fm1_an.batt + ((int32_t)(v * 16u) - (int32_t)fm1_an.batt) / 8 : (int32_t)(v * 16u));\n"
       "        else {\n            fm1_an.master = (uint16_t)v;\n"),
      ("    if (odd && n == 0u) {\n        ch = FM1_ADC_MASTER;\n        rowbit = 0;\n    }\n",
       "    fm1_an.bnow = 0;\n"
       "    if (odd && n == 0u) {\n        ch = FM1_ADC_MASTER;\n        rowbit = 0;\n"
       "        if (!(++fm1_an.bdiv & 63u)) {              /* one of the pot's slots in 64 */\n"
       "            ch = FM1_ADC_BATT;\n            fm1_an.bnow = 1;\n        }\n    }\n"))
patch("dock/hb_module.h",
      ("    void (*sound_name)(const char *s);\n} hb_host_t;\n",
       "    void (*sound_name)(const char *s);\n"
       "    /* URANUS 16's build only (its tools/battery.py) */\n"
       "    uint32_t batt_tag;                          /* 0x42415454 */\n"
       "    int32_t (*battery)(void);                   /* the battery's reading x 16, -1 none */\n} hb_host_t;\n"))
patch("src/dock.c",
      ("static const hb_host_t HOST = {\n",
       "static int32_t h_battery(void)                 /* (tools/battery.py, URANUS 16) */\n{\n"
       "#if BOARD_SMK37\n    return -1;\n#else\n    return fm1_an.con && fm1_an.batt ? (int32_t)fm1_an.batt : -1;\n#endif\n}\n"
       "static const hb_host_t HOST = {\n"),
      ("h_key_ch, h_sound_name,\n};", "h_key_ch, h_sound_name,\n    0x42415454u, h_battery,\n};"))
print("battery.py: the battery's reading added")
