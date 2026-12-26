#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""SOTN Ultimate Alternate: the language area (game_mod.h MOD_LANG_AREA,
MOD_LANG_AREA_LEN bytes), read at boot after the resident module's high part
(resident.c ModResBoot; build_resident.sh appends it to BIN/ULTIMATE.BIN).

Upstream fills it with the JP dub's text (gen_jp_retrans.py). Here the names
and descriptions follow the Script (text_packs.py), so it holds the
add-on's code first (build_resident.sh LANGF: build/us/mod/resident/
resident_lang.bin) and the subtitles' block (gen_subtitles.py) at the end, its
address in the last word (game_mod.h MOD_SUB_PTR).

Output: build/us/lang_area.bin."""
import os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../.."))
OUT = os.path.join(ROOT, "build/us/lang_area.bin")
CODE = os.path.join(ROOT, "build/us/mod/resident/resident_lang.bin")
sys.path.insert(0, HERE)
import gen_subtitles  # noqa: E402

AREA, AREA_LEN = 0x801F0000, 0x7800  # game_mod.h MOD_LANG_AREA(_LEN)


def main():
    code = open(CODE, "rb").read()
    subs = gen_subtitles.build()
    at = AREA_LEN - 4 - len(subs) & ~3  # (at the end: the free room is one block)
    if at < len(code):
        sys.exit("FAIL lang_area: %d bytes over" % (len(code) - at))
    blob = bytearray(AREA_LEN)
    blob[:len(code)] = code
    blob[at:at + len(subs)] = subs
    struct.pack_into("<I", blob, AREA_LEN - 4, AREA + at)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    open(OUT, "wb").write(blob)
    print("lang_area: code %d bytes, subtitles %d bytes at 0x%08X, %d free"
          % (len(code), len(subs), AREA + at, at - len(code)))


if __name__ == "__main__":
    main()
