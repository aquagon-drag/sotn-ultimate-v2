#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""The release's leak gate: the retranslation's text left in the patch.

  rt_leak_scan.py HOLLOW.bin FULL.bin   every file of the hollow disc
                                        (make_hollow.ts, KEEP_HOLLOW=1; the
                                        file table read from the full disc)
  rt_leak_scan.py                       survey: the build's files with
                                        txt_rt's runs blank

Exits 1 on a hit in hollow mode. The text: every string of the patched
JP disc's DRA tables, the Librarian's, the SEL area names and every voiced
script run of its overlays, in the encodings the build uses (to_s, to_bios,
plain ASCII) and as the patch's own bytes. A hit: 12 bytes in a row of it
(6 different ones at least) that the retail US file at the same path lacks,
not found anywhere on the US or PSP discs either (disks/us, disks/psp:
the same words) and not in the project's own wording (rt_overrides.tsv,
text_rt.py's FIT_TEXT / SATURN_RT / SATURN_BESTIARY_RT, the familiars' and
the priest's subtitles).
Hits reviewed as the project's own text that happens to share 12 bytes
with the retranslation are listed in rt_leak_allow.tsv (disc path, the
hit's bytes in hex, why) and skipped. Prints per file the hits' offsets,
bytes and text."""
import glob
import json
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.normpath(os.path.join(HERE, "..", "..")))
import gen_subtitles as GS  # noqa: E402
import txt_rt_recipe as R  # noqa: E402

sys.path.insert(0, HERE)
T, TP, PS = R.T, R.TP, R.PS
W = 12


def corpus():
    jd = T.Jp(open(T.JP_DRA, "rb").read())
    texts = []
    dra = jd.d
    for base, n, st, fields in ((T.JP_EQUIP[0], 217, 0x34, ((0, 8), (4, 12))), (T.JP_ACC[0], 90, 0x20, ((0, 8), (4, 12))),
                                (T.JP_RELIC[0], 30, 0x10, ((0, 12), (4, 12))), (T.JP_SPELL[0], 28, 0x1C, ((0, 12), (8, 12))),
                                (T.JP_ENEMY[0], 400, 0x28, ((0, 8),)), (T.JP_MENU[0], 85, 4, ((0, 8),)),
                                (T.JP_HELP, 9, 4, ((0, 12),)), (T.JP_SAVEMSG[0], T.JP_SAVEMSG[1], 4, ((0, 12),))):
        for i in range(n):
            for f, enc in fields:
                off = jd.u32(base + i * st + f) - T.DRA_BASE
                if not 0 <= off < len(dra):
                    continue
                k = R.str_len(dra, off, str(enc))
                try:
                    texts.append((R.decode(jd, dra, off, k, str(enc)), dra[off:off + k]))
                except ValueError:
                    pass
    for p in glob.glob(os.path.join(T.INPUT_DIR, "**", "*.BIN"), recursive=True):
        rel = os.path.relpath(p, T.INPUT_DIR)
        b = open(p, "rb").read()
        for _, _, o, n, _ in R.script_runs(rel, jd):
            texts.append((R.decode(jd, b, o, n, "12"), b[o:o + n]))
    lib = open(T.JP_LIB, "rb").read()
    for i in range(T.LIB_ENEMIES):
        o = R.struct.unpack_from("<I", lib, T.LIB_DESC_TAB + 4 * i)[0] - T.LIB_BASE
        k = lib.index(b"\0", o) - o
        texts.append((R.decode(jd, lib, o, k, "12l"), lib[o:o + k]))
    sel = open(T.JP_SEL, "rb").read()
    for i in range(80):
        o = R.struct.unpack_from("<I", sel, T.SEL_PLACE_TAB + 4 * i)[0] - 0x80180000
        if 0 <= o < len(sel):
            k = sel.index(b"\0", o) - o
            try:
                texts.append((R.decode(jd, sel, o, k, "12"), sel[o:o + k]))
            except ValueError:
                pass
    ours = set()
    own = list(T.FIT_TEXT.values()) + [v for v in T.SATURN_RT.values() if isinstance(v, str)] + \
        list(T.SATURN_BESTIARY_RT.values())
    own += [v[1] for v in T.read_overrides().values() if v[1]]
    # Gerardo's own subtitles for the familiars and the priest (2026-12-10)
    # (dub_subtitles.py) and the engine's other lines (gen_subtitles.py)
    def strings(v):
        if isinstance(v, str):
            yield v
        elif isinstance(v, (dict, list, tuple)):
            for x in (v.values() if isinstance(v, dict) else v):
                yield from strings(x)
    for v in vars(GS).values():
        if isinstance(v, (dict, list, tuple)):
            for b in strings(v):
                own.append(b.replace("\n", " "))
                own += b.split("\n")
                e = b.encode("latin1", "ignore")
                ours.update(e[i:i + W] for i in range(len(e) - W + 1))
    for line in own:
        for e in (R.lenient(line, "s"), R.lenient(line, "b"), line.encode("latin1", "ignore")):
            for i in range(len(e) - W + 1):
                ours.add(e[i:i + W])
    wins = {}
    for text, raw in texts:
        for line in text.split("\n"):
            encs = [R.lenient(line, "s"), R.lenient(line, "b"), line.encode("latin1", "ignore")]
            for e in encs:
                for i in range(len(e) - W + 1):
                    w = e[i:i + W]
                    if len(set(w)) >= 6:
                        wins.setdefault(w, line)
        for i in range(len(raw) - W + 1):
            w = raw[i:i + W]
            if len(set(w)) >= 6:
                wins.setdefault(w, "(patch bytes)")
    return {w: v for w, v in wins.items() if w not in ours}


def disc_blob(sub):
    out = []
    for p in glob.glob(os.path.join(T.ROOT, "disks", sub, "**", "*"), recursive=True):
        if os.path.isfile(p) and os.path.getsize(p) < 40 << 20:
            out.append(open(p, "rb").read())
    return b"\0".join(out)


ELSEWHERE = None


def elsewhere(hit):
    """the hit's bytes on the US or the PSP disc"""
    global ELSEWHERE
    if ELSEWHERE is None:
        ELSEWHERE = disc_blob("us") + b"\0" + disc_blob("psp")
    return hit in ELSEWHERE


iso_files = R.iso_files


ALLOW = set()
_allow = os.path.join(HERE, "rt_leak_allow.tsv")
if os.path.exists(_allow):
    for _ln in open(_allow, encoding="utf-8"):
        if _ln.strip() and not _ln.startswith("#"):
            _p = _ln.rstrip("\n").split("\t")
            ALLOW.add((_p[0], _p[1]))


def scan(name, data, us, wins):
    hits = []
    i, end = 0, len(data) - W + 1
    while i < end:
        w = bytes(data[i:i + W])
        if w in wins and w not in us:
            j = i + 1
            while j < end and bytes(data[j:j + W]) in wins:
                j += 1
            hb = bytes(data[i:j + W - 1])
            if not elsewhere(hb) and (name, hb.hex()) not in ALLOW:
                hits.append((i, j + W - 1 - i, wins[w], hb))
            i = j + W - 1
            continue
        i += 1
    if hits:
        print("%s: %d hits, %d bytes" % (name, len(hits), sum(h[1] for h in hits)))
        for o, n, line, hb in hits[:8]:
            print("   0x%X +%d  %s  %r  (%r)" % (o, n, hb.hex(), hb, line[:60]))
    return sum(h[1] for h in hits)


def hollow(hpath, fpath):
    wins = corpus()
    us_root = os.path.join(T.ROOT, "disks/us")
    with open(hpath, "rb") as f:
        img = f.read()
    files = iso_files(open(fpath, "rb").read(65536 * 2352))
    total = 0
    for path, (lba, size) in sorted(files.items()):
        data = b"".join(img[(lba + k) * 2352 + 24:(lba + k) * 2352 + 24 + 2048] for k in range((size + 2047) // 2048))[:size]
        if not data.strip(b"\0") or path.startswith("SD/XA") or path.endswith((".STR", ".XA")):
            continue
        usp = os.path.join(us_root, path)
        us = open(usp, "rb").read() if os.path.exists(usp) else b""
        total += scan(path, data, us, wins)
    print("rt_leak_scan: %d bytes of retranslation text in the patch's disc" % total)
    return total


def main():
    if len(sys.argv) == 3:
        sys.exit(1 if hollow(sys.argv[1], sys.argv[2]) else 0)
    wins = corpus()
    rec = json.loads(subprocess.run([sys.executable, os.path.join(HERE, "txt_rt_recipe.py")],
                                    capture_output=True, check=True).stdout)
    blank = {}
    for disc, f in rec["files"].items():
        blank[os.path.basename(disc) if disc != "SD/TXT_RT.BIN" else "TXT_RT.BIN"] = f["runs"]
    us_files = {os.path.basename(p): p for p in glob.glob(os.path.join(T.ROOT, "disks/us/**/*.BIN"), recursive=True)}
    total = 0
    for p in sorted(glob.glob(os.path.join(TP.BUILD, "*.BIN"))):
        name = os.path.basename(p)
        data = bytearray(open(p, "rb").read())
        for x, _, _, n in blank.get(name, []):
            data[x:x + n] = bytes(n)
        us = open(us_files[name], "rb").read() if name in us_files else b""
        hits = []
        i, end = 0, len(data) - W + 1
        while i < end:
            w = bytes(data[i:i + W])
            if w in wins and w not in us:
                j = i + 1
                while j < end and bytes(data[j:j + W]) in wins:
                    j += 1
                hits.append((i, j + W - 1 - i, wins[w]))
                i = j + W - 1
                continue
            i += 1
        if hits:
            total += sum(n for _, n, _ in hits)
            print("%s: %d hits, %d bytes" % (name, len(hits), sum(h[1] for h in hits)))
            for o, n, line in hits[:6]:
                print("   0x%X +%d  %r" % (o, n, line[:70]))
    print("rt_leak_scan: %d bytes of retranslation text left in the build's files" % total)


if __name__ == "__main__":
    main()
