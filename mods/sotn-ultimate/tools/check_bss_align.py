#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
# SOTN Ultimate add-on: no misaligned variables. maspsx (aspsx 2.34 mode)
# packs an object's .bss / .data variables in declaration order and aligns
# one only by its own size, so a 1-byte static ahead of the engine's own
# variables shifts them off their 4-byte boundaries: a word load from there
# is an address error on a PlayStation (POPS crashed at every cutscene; the
# fast emulators do not check). Fails the build if a cutscene state variable
# or any of the add-on's g_Mod... variables is not 4-aligned.
import glob, re, sys

WORD = {"g_Dialogue", "g_SkipCutscene", "skip_cutscene", "g_CutsceneFlags",
        "g_IsCutsceneDone", "dialogue_started", "msgBoxTpage"}
bad = []
for m in sorted(glob.glob("build/us/*.map")):
    sec = obj = None
    for line in open(m, errors="replace"):
        h = re.match(r"^ (\.\w+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+)", line)
        if h:
            sec, obj = h.group(1), h.group(4)
            continue
        s = re.match(r"^\s+0x([0-9a-f]{8,16})\s+([A-Za-z_]\w*)\s*$", line)
        if not s or sec not in (".bss", ".sbss", ".data", ".sdata"):
            continue
        a, name = int(s.group(1), 16), s.group(2)
        if a < 0x80000000 or a % 4 == 0 or name.startswith("__pad__"):
            continue
        if name in WORD or name.startswith("g_Mod"):
            bad.append("%s: %s at 0x%08X (%s)" % (m.split("/")[-1], name, a, obj.split("/")[-1]))
if bad:
    print("FAIL bss align: %d variables off their 4-byte boundary:" % len(bad))
    print("\n".join("  " + b for b in bad[:40]))
    sys.exit(1)
print("OK   bss align: cutscene state and g_Mod variables 4-aligned in every map")
