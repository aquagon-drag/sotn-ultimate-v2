#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""The release side of the builder's txt_rt converter (src/txt_rt.ts): where
each byte of the build that carries the retranslation's text comes from on
the player's patched Japanese disc, so the patch carries none of them:
SD/TXT_RT.BIN (text_packs.py's RT pack), LIB.BIN's mod_lib_rt.h strings
(text_rt.lib_rt) and the cutscenes' RT copies (psp_script.py: the
overlays' spills, TOP's / CEN's g_ModRtCopy arrays, also in CENP.BIN) and
ST0's prologue scroll for the JP dub (prologue_scroll.py).

Prints JSON (the rest goes to stderr):
  srcs:  [JP file, enc, off, n, to]: n bytes at off in the patched JP disc's
         file; enc "8" / "12" / "12l": that run decoded (text_rt.Jp's ENC8 /
         ENC12, 0x01 a new line; "12l": lib_enc12, codes 2-0x1F left out),
         renamed (rt_names), then encoded to "s" (to_s), "b" (to_bios) or "a"
         (ASCII, text_rt.PLAIN's letters), the
         characters an encoding lacks left out; "raw": the bytes as they
         are; "adv": rt_font8's advances (text_rt.rt8_table)
  files: {disc path: {md5, runs, csums}}
         runs: [file offset, src, offset in the src's bytes, n]; src -1:
         [chunk start + 6, -1, chunk, 2], TXT_RT.BIN's chunk checksum
         csums: TXT_RT.BIN's chunks [start, size, the sum of the payload's
         other words]
What stays in the patch: the chunk headers and pointers, rt_font.c /
rt_ext.c's code, the US / mod text the pack keeps or puts back, the
project's own wording (overrides, FIT_TEXT, the Saturn names and lines,
the sound titles), the spaces and pen bytes that centre text, and the
script codes around the cutscenes' text. stderr names any 3 letters in a
row of retranslation text that did not come from the disc."""
import contextlib
import hashlib
import json
import os
import re
import struct
import sys

TOOLS = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
sys.path.insert(0, TOOLS)

import psp_script as PS  # noqa: E402
import rt_names  # noqa: E402
import text_packs as TP  # noqa: E402
import text_rt as T  # noqa: E402

DRA, SEL, LIB = "DRA.BIN", "ST/SEL/SEL.BIN", "ST/LIB/LIB.BIN"


def decode(jd, data, o, n, enc):
    out = ""
    for c in data[o:o + n]:
        if enc == "8":
            if c in T.ENC8_SUB:
                out += T.ENC8_SUB[c]
            elif c < 0x5F:
                out += chr(c + 0x20)
            else:
                raise ValueError("ENC8 0x%02X" % c)
        elif c == 1:
            out += "\n"
        elif enc == "12l" and c < 0x20:
            pass
        elif c >= 0x80:
            a, b = jd.dte[c - 0x80]
            out += jd.g12(a) + jd.g12(b)
        else:
            out += jd.g12(c)
    return rt_names.rename(out)


def to_ascii(c):
    c = T.PLAIN.get(c, c)
    assert " " <= c <= "~", c
    return c.encode()


def lenient(text, to):
    f = T.to_s if to == "s" else T.to_bios if to == "b" else to_ascii
    out = b""
    for ch in text:
        try:
            out += f(ch)
        except AssertionError:
            pass
    return out


class Srcs:
    """the sources, as the page makes them"""

    def __init__(self, jd):
        self.jd = jd
        self.specs, self.data, self.idx, self.files, self.made = [], [], {}, {}, {}

    def file(self, f):
        if f not in self.files:
            self.files[f] = open(os.path.join(T.INPUT_DIR, f), "rb").read()
        return self.files[f]

    def bytes_of(self, spec):
        key = tuple(spec)
        if key not in self.made:
            f, enc, o, n, to = spec
            d = self.file(f)
            if enc == "raw":
                b = d[o:o + n]
            elif enc == "adv":
                b = bytes(x for _, x in T.rt8_table())
            else:
                b = lenient(decode(self.jd, d, o, n, enc), to)
            self.made[key] = b
        return self.made[key]

    def add(self, spec):
        key = tuple(spec)
        if key not in self.idx:
            self.idx[key] = len(self.specs)
            self.specs.append(list(spec))
            self.data.append(self.bytes_of(spec))
        return self.idx[key]


LETTERS = {"b": rb"[A-Za-z]{3}", "a": rb"[A-Za-z]{3}", "s": rb"[\x21-\x3A\x41-\x5A]{3}"}
LIT = []  # (what, retranslation text bytes no source gave)
UNITS = []  # (what, [(offset, src, src offset, n)]): each put's pieces, for copies()


def put(srcs, pv, off, data, specs, what, to=None, strict=False, unit=True):
    """data, at off (pv: offset -> (src, offset)), from specs' bytes where
    they have them: the count of bytes given"""
    corpus = [srcs.bytes_of(s) for s in specs]
    cov = bytearray(len(data))
    pieces = []
    for p, k, o, n in align(data, corpus):
        sk = srcs.add(specs[k])
        for j in range(n):
            pv.setdefault(off + p + j, (sk, o + j))
        cov[p:p + n] = bytes([1]) * n
        pieces.append((off + p, sk, o, n))
    if unit and pieces:
        UNITS.append((what, pieces))
    miss = bytes(c for c, v in zip(data, cov) if not v)
    if (strict and miss.strip(b"\x00 ")) or (to and re.search(LETTERS[to], miss)):
        LIT.append((what, miss))
    return sum(cov)


def str_len(d, off, enc):
    e = off
    while d[e] != 0 and not (enc == "8" and d[e] == 0xFF):
        e += 1
    return e - off


def src_of(e, jd):
    """(DRA offset, enc) of the patch string text_rt.build read for e"""
    t, i, f = e.table, e.idx, e.field
    nm = f == "name"
    at = None
    if t == "equip":
        j = T.equip_jp(i)
        if j is not None:
            at, enc = T.JP_EQUIP[0] + j * 0x34 + (0 if nm else 4), "8" if nm else "12"
    elif t == "acc" and i < 90:
        at, enc = T.JP_ACC[0] + i * 0x20 + (0 if nm else 4), "8" if nm else "12"
    elif t == "relic" and i < 30:
        at, enc = T.JP_RELIC[0] + i * 0x10 + (0 if nm else 4), "12"
    elif t == "spell" and f != "combo":
        at, enc = T.JP_SPELL[0] + i * 0x1C + (0 if nm else 8), "12"
    elif t == "enemy" and i < 400:
        at, enc = T.JP_ENEMY[0] + i * 0x28, "8"
    elif t == "menu" and i not in T.MENU_KEEP:
        if i < 85:
            at, enc = T.JP_MENU[0] + 4 * i, "8"
        elif T.MENU_US_ONLY.get(i):
            at, enc = T.JP_HELP + 4 * T.MENU_US_ONLY[i][0], "12"
    elif t == "help":
        at, enc = T.JP_HELP + 4 * i, "12"
    if at is None:
        return None
    return jd.u32(at) - T.DRA_BASE, enc


def align(target, corpus):
    """[(pos, corpus index, offset, n)]: target greedily as the longest runs
    found in the corpus' byte strings (a byte found nowhere is skipped)"""
    out, p = [], 0
    while p < len(target):
        best = None
        for k, s in enumerate(corpus):
            n = 0
            while p + n < len(target) and target[p:p + n + 1] in s:
                n += 1
            if n and (best is None or n > best[2]):
                best = (k, s.find(target[p:p + n]), n)
        if best:
            out.append((p,) + best)
            p += best[2]
        else:
            p += 1
    return out


def script_runs(rel, jd):
    """[[rel, "12", offset, n, "b"]]: each text run of a patched JP
    overlay's voiced script lines (rt_script.rt_segments' scan)"""
    b = open(os.path.join(T.INPUT_DIR, rel), "rb").read()
    runs = set()
    for m in re.finditer(rb"\x09([\x30-\x53])(.)", b, re.S):
        sid = (m.group(1)[0] << 4) | m.group(2)[0]
        if not (PS.VOICE_LO - 2 <= sid <= PS.VOICE_HI):
            continue
        i = m.end()
        while i < len(b):
            if b[i] >= 0x20:
                s0 = i
                while i < len(b) and b[i] >= 0x20:
                    try:
                        decode(jd, b, i, 1, "12")
                    except ValueError:
                        break
                    i += 1
                if i > s0:
                    runs.add((s0, i - s0))
                if i < len(b) and b[i] >= 0x20:
                    break
                continue
            name = PS.NAMES.get(b[i])
            if name is None or name in PS.SEG_END or name == "SCRIPT_SWITCH":
                break
            i += 1 + sum(PS.OPS[name][1])
    return [[rel, "12", o, n, "b"] for o, n in sorted(runs)]


def parse(F, d):
    """the file's chunks [(start, size)] and the RT pack's records"""
    npk = d["MOD_TEXT_PACKS"]
    magic = struct.pack("<I", d["MOD_TEXT_MAGIC"])
    chunks, copies, ptrs = [], [], []
    pos = 0
    while pos < len(F):
        if F[pos:pos + 4] != magic:
            pos += 0x800
            continue
        size = struct.unpack_from("<H", F, pos + 4)[0]
        chunks.append((pos, size))
        offs = struct.unpack_from("<%dH" % npk, F, pos + 12 + npk)
        for p, o in enumerate(offs):
            if not o:
                continue
            assert p == TP.PACK_RT, "TXT_RT.BIN: a pack other than RT"
            q = pos + o
            while True:
                t, n = struct.unpack_from("<HH", F, q)
                if t == 0:
                    break
                if t == 1:
                    copies.append((q + 8, struct.unpack_from("<I", F, q + 4)[0], n))
                    q += 8 + n + (-n % 4)
                else:
                    slots, base = struct.unpack_from("<II", F, q + 4)
                    ptrs.append((slots, base, [struct.unpack_from("<HH", F, q + 12 + 4 * k) for k in range(n)]))
                    q += 12 + 4 * n
        pos += 0x2000
    return chunks, copies, ptrs


def merge(items):
    """runs from {offset: (src, offset)} items"""
    out = []
    for x, (s, o) in sorted(items):
        r = out[-1] if out else None
        if r and r[1] == s and r[0] + r[3] == x and r[2] + r[3] == o:
            r[3] += 1
        else:
            out.append([x, s, o, 1])
    return out


def header_arrays(path, kind=r"static const char\* const"):
    """{name: [bytes]} of a generated header's string arrays"""
    out = {}
    src = open(path, encoding="latin1").read()
    for m in re.finditer(kind + r" (\w+)\[\] = \{(.*?)\};", src, re.S):
        out[m[1]] = [re.sub(r"\\([0-7]{3})", lambda x: chr(int(x[1], 8)), s).encode("latin1")
                     for s in re.findall(r'"((?:[^"\\]|\\[0-7]{3})*)"', m[2])]
    return out


def txt_rt(srcs, stat):
    """SD/TXT_RT.BIN: (its bytes, {offset: (src, offset)}, chunks)"""
    jd = srcs.jd
    d = TP.c_defines()
    syms = TP.dra_symbols()
    ram = TP.Ram(TP.dra_image(os.path.join(TP.BUILD, "DRA.BIN"), syms), syms["g_ModDub"])
    packs, rt_packs, info = TP.all_packs(ram, syms, d)
    assert info, "txt_rt_recipe: no retranslation in this build"
    rt_chunks = TP.encode_chunks(rt_packs, d, lambda c: d["MOD_TEXT_CHUNK_LEN"], "8 chunks")
    F = TP.rt_file(rt_chunks, TP.rt_layout(d, TP.rt_lba())[0])
    assert F == open(TP.RT_FILE, "rb").read(), "txt_rt_recipe: %s is not this build's" % TP.RT_FILE
    dra = srcs.file(DRA)
    chunks, copies, ptrs = parse(F, d)
    where = {}  # RAM address -> file offset (the RT pack's copies)
    for x, dst, n in copies:
        for k in range(n):
            assert dst + k not in where
            where[dst + k] = x + k
    slot = {}
    for tb, base, items in ptrs:
        for w, o in items:
            slot[tb + 4 * w] = base + o
    pv = {}  # RAM address -> (src, offset)

    def mark(what, addr, data, specs, **kw):
        got = bytes(F[where[addr + k]] for k in range(len(data)))
        assert got == data, (what, got, data)
        stat[what] = stat.get(what, 0) + put(srcs, pv, addr, data, specs, what, **kw)

    for e in info["ents"]:
        if e.new is None or e.new == e.us:
            continue
        so = src_of(e, jd)
        if so is None:
            continue
        off, enc = so
        spec = [DRA, enc, off, str_len(dra, off, enc), "s" if e.kind == "s" else "b"]
        mark("strings", slot[e.slot], e.new, [spec], strict=not e.action.startswith("override text"), unit=False)
    for i, r in enumerate(info["saves"]):
        if r[3] is None:
            continue
        off = jd.u32(T.JP_SAVEMSG[0] + 4 * T.SAVEMSG[i][1]) - T.DRA_BASE
        mark("save messages", r[0], r[3].rstrip(b"\x00"), [[DRA, "12", off, str_len(dra, off, "12"), "b"]], to="b",
             unit=False)
    fs = TP.dra_symbols(os.path.join(TP.RTFONT, "rtfont.elf"))
    widths, glyphs = T.rt_font()
    for addr, spec in ((fs["g_ModRtW"], [DRA, "raw", T.JP_FONT_W, len(widths), ""]),
                       (fs["g_ModRtGlyph"], [DRA, "raw", T.JP_FONT, len(glyphs), ""]),
                       (fs["g_ModRtW8"], [DRA, "adv", 0, 0, ""])):
        mark("font", addr, srcs.bytes_of(spec), [spec], unit=False)
    if info["ext"]:
        a, blob = info["ext"]
        c = d["MOD_RT_EXT_COPY"]
        mark("endings", c + 8, blob[c - a + 8:], script_runs(PS.OVERLAYS["sel"][0], jd), to="b", unit=False)
    return F, {where[a]: v for a, v in pv.items()}, chunks


def lib_rt(srcs, pv):
    """ST/LIB/LIB.BIN: text_rt.lib_rt's descriptions, menu words and Tactics
    names (mod_lib_rt.h; the Saturn monsters' and the sound titles are the
    project's), found through their pointer arrays"""
    data = open(os.path.join(TP.BUILD, "LIB.BIN"), "rb").read()
    jl = srcs.file(LIB)
    us = open(T.US_LIB, "rb").read()
    arr = header_arrays(T.LIB_HEADER)
    u32 = lambda o: struct.unpack_from("<I", jl, o)[0] - T.LIB_BASE  # noqa: E731

    def spec(o, enc, to):
        return [LIB, enc, o, jl.index(b"\0", o) - o, to]
    je = struct.unpack_from("<%dH" % T.LIB_ENEMIES, jl, T.LIB_ENEMY_TAB)
    ue = struct.unpack_from("<%dH" % T.LIB_ENEMIES, us, T.LIB_ENEMY_TAB)
    items = [("g_ModLibRtDesc", b, spec(u32(T.LIB_DESC_TAB + 4 * je.index(e)), "12l", "b")) for b, e in enumerate(ue)]
    items += [("g_ModLibRtMenu", k, spec(u32(T.LIB_JP_MENU[0] + 4 * j), "12l", "b"))
              for k, j in enumerate(T.LIB_MENU_FROM_JP)]
    items += [("g_ModLibRtTactics", k, spec(u32(T.LIB_JP_TACTICS[0] + 4 * k), "8", "s"))
              for k in range(T.LIB_JP_TACTICS[1])]
    where = {}
    for name in ("g_ModLibRtDesc", "g_ModLibRtMenu", "g_ModLibRtTactics"):
        rows = arr[name]
        found = []
        for q in range(0, len(data) - 4 * len(rows) + 1, 4):
            ps = struct.unpack_from("<%dI" % len(rows), data, q)
            if all(T.LIB_BASE <= v < T.LIB_BASE + len(data) and
                   data[v - T.LIB_BASE:v - T.LIB_BASE + len(r) + 1] == r + b"\0" for v, r in zip(ps, rows)):
                found.append([v - T.LIB_BASE for v in ps])
        assert len(found) == 1, ("LIB.BIN", name, len(found))
        where[name] = found[0]
    got = 0
    for name, k, sp in items:
        got += put(srcs, pv, where[name][k], arr[name][k], [sp], "LIB %s %d" % (name, k), to=sp[4])
    return data, got


def cutscenes(srcs, out):
    """the cutscenes' RT copies: each overlay's spill (psp_script.py's
    --apply), TOP's / CEN's g_ModRtCopy arrays (also compiled into CENP)"""
    jd = srcs.jd
    built = {}
    n = 0
    for p in json.load(open(PS.PATCHES)):
        ovl = p["ovl"]
        if ovl in PS.RT_EXT:
            continue
        rel = PS.OVERLAYS[ovl][0]
        data = open(os.path.join(PS.ROOT, p["bin"]), "rb").read()
        mr = re.search(r"0x([0-9a-f]+)\s+g_ModRtSpill\n", open(os.path.join(PS.ROOT, p["map"])).read())
        corpus = None
        for sc in p["spill"]["scripts"]:
            if not (sc.get("rt_tokens") and "rt_at" in sc):
                continue
            addr = int(mr[1], 16) + sc["rt_at"]
            toks = [tuple(tuple(a) if isinstance(a, list) else a for a in t) for t in sc["rt_tokens"]]
            code = bytes(PS.assemble(PS.resolve(toks, addr)))
            o = addr - PS.BASE
            assert data[o:o + len(code)] == code, (ovl, "RT copy")
            corpus = corpus or script_runs(rel, jd)
            n += put(srcs, out.setdefault(rel, {}), o, code, corpus, "%s RT copy" % ovl, to="b")
            built[rel] = data
    for ovl, bins in (("top", ["ST/TOP/TOP.BIN"]), ("cen", ["ST/CEN/CEN.BIN", "BIN/CENP.BIN"])):
        rel = PS.OVERLAYS[ovl][0]
        hdr = os.path.join(PS.ROOT, "src/st/%s/mod_psp_script.h" % ovl)
        src = open(hdr).read()
        corpus = script_runs(rel, jd)
        for m in re.finditer(r"u8 (g_ModRtCopy\d+)\[\] __attribute__\(\(section\(\"\.rodata\"\)\)\) = \{(.*?)\};", src, re.S):
            code = bytes(int(x, 16) for x in re.findall(r"0x([0-9A-Fa-f]{2})", m[2]))
            for disc in bins:
                data = open(os.path.join(TP.BUILD, os.path.basename(disc)), "rb").read()
                at = [x.start() for x in re.finditer(re.escape(code), data)]
                assert len(at) == 1, (disc, m[1], len(at))
                n += put(srcs, out.setdefault(disc, {}), at[0], code, corpus, "%s %s" % (disc, m[1]), to="b")
                built[disc] = data
    return built, n


def prologue(srcs, out):
    """ST0's g_ModScrollJp (prologue_scroll.py: the JP dub's scroll, the
    retranslation's lines in ASCII), from the patched ST0's ENC12 lines"""
    import prologue_scroll as PSc
    rel = "ST/ST0/ST0.BIN"
    jp = PSc.script(PSc.jp_paragraphs(), "retranslation")
    data = open(os.path.join(TP.BUILD, "ST0.BIN"), "rb").read()
    at = [m.start() for m in re.finditer(re.escape(jp), data)]
    assert len(at) == 1, ("ST0.BIN: g_ModScrollJp", len(at))
    b = srcs.file(rel)
    specs = []
    for m in re.finditer(rb"[\x20-\xff]{4,}", b):
        try:
            t = lenient(decode(srcs.jd, b, m.start(), m.end() - m.start(), "12"), "a")
        except ValueError:
            continue
        if any(t[i:i + 8] in jp for i in range(len(t) - 7)):
            specs.append([rel, "12", m.start(), m.end() - m.start(), "a"])
    n = put(srcs, out.setdefault(rel, {}), at[0], jp, specs, "prologue scroll", to="a")
    return {rel: data}, n


def iso_files(img):
    """{path: (lba, size)} of a MODE2/2352 disc image's ISO 9660 files"""
    sec = lambda lba: img[lba * 2352 + 24:lba * 2352 + 24 + 2048]  # noqa: E731
    out = {}

    def walk(lba, size, pre):
        for k in range((size + 2047) // 2048):
            d = sec(lba + k)
            o = 0
            while o < 2048 and d[o]:
                ext, sz = struct.unpack_from("<I", d, o + 2)[0], struct.unpack_from("<I", d, o + 10)[0]
                name = d[o + 33:o + 33 + d[o + 32]]
                if name not in (b"\0", b"\1"):
                    nm = name.decode("latin1").split(";")[0]
                    if d[o + 25] & 2:
                        walk(ext, sz, pre + nm + "/")
                    else:
                        out[pre + nm] = (ext, sz)
                o += d[o]
    root = sec(16)[156:156 + 34]
    walk(struct.unpack_from("<I", root, 2)[0], struct.unpack_from("<I", root, 10)[0], "")
    return out


def copies(srcs, out, built):
    """the same retranslation text elsewhere in the build (BO6RIC2's
    copy of BO6's, the Bestiary's descriptions in ARC_F2 and LIB, ...): a
    put's piece of 8 bytes or more found again, with the put's other pieces
    that line up with it there"""
    with open(os.path.join(PS.ROOT, "build/sotn_ultimate.bin"), "rb") as f:
        disc = iso_files(f.read(65536 * 2352))
    by_name = {}
    for p in disc:
        by_name.setdefault(os.path.basename(p), []).append(p)
    files = {}
    for p in sorted(os.listdir(TP.BUILD)):
        if p.endswith(".BIN") and p != "TXT_RT.BIN" and len(by_name.get(p, [])) == 1:
            files[by_name[p][0]] = open(os.path.join(TP.BUILD, p), "rb").read()
    got = {}
    for what, pieces in UNITS:
        for x0, s0, o0, n0 in pieces:
            if n0 < 8:
                continue
            anchor = srcs.data[s0][o0:o0 + n0]
            for path, data in files.items():
                pv = out.setdefault(path, {})
                at = data.find(anchor)
                while at >= 0:
                    d = at - x0
                    if at not in pv:
                        # the anchor, and the unit's other pieces where they line up with it
                        ok = [q for q in pieces if 0 <= q[0] + d and q[0] + d not in pv and
                              data[q[0] + d:q[0] + d + q[3]] == srcs.data[q[1]][q[2]:q[2] + q[3]]]
                        for x, sk, o, n in ok:
                            for j in range(n):
                                pv.setdefault(x + d + j, (sk, o + j))
                        got[path] = got.get(path, 0) + sum(q[3] for q in ok)
                        built.setdefault(path, data)
                    at = data.find(anchor, at + 1)
    for path in [p for p, v in out.items() if not v]:
        del out[path]
    return sum(got.values()), got


def make():
    files = {}
    jd = T.Jp(open(T.JP_DRA, "rb").read())
    srcs = Srcs(jd)
    stat = {}
    F, pv, chunks = txt_rt(srcs, stat)
    out = {"SD/TXT_RT.BIN": pv}
    built = {"SD/TXT_RT.BIN": F}
    lib, stat["Librarian"] = lib_rt(srcs, out.setdefault(LIB, {}))
    built[LIB] = lib
    more, stat["cutscenes"] = cutscenes(srcs, out)
    built.update(more)
    more, stat["prologue scroll"] = prologue(srcs, out)
    built.update(more)
    stat["copies"], got = copies(srcs, out, built)
    print("txt_rt: copies: %s" % ", ".join("%s %d" % kv for kv in sorted(got.items())), file=sys.stderr)
    for disc, pv in out.items():
        data = built[disc]
        assert all(data[x] == srcs.data[s][o] for x, (s, o) in pv.items()), disc
        runs = merge(pv.items())
        csums = []
        if disc == "SD/TXT_RT.BIN":
            tmpl = bytearray(data)
            for x in pv:
                tmpl[x] = 0
            for ci, (st, size) in enumerate(chunks):
                base = sum(struct.unpack_from("<%dH" % ((size - 8) // 2), tmpl, st + 8)) & 0xFFFF
                full = (base + sum(srcs.data[s][o] << (8 * (x & 1)) for x, (s, o) in pv.items()
                                   if st + 8 <= x < st + size)) & 0xFFFF
                assert full == struct.unpack_from("<H", data, st + 6)[0], "chunk %d checksum" % ci
                csums.append([st, size, base])
                runs.append([st + 6, -1, ci, 2])
        files[disc] = {"md5": hashlib.md5(data).hexdigest(), "runs": runs, "csums": csums}
        print("txt_rt: %s %d bytes from the patched JP disc, %d runs" % (disc, len(pv), len(runs)), file=sys.stderr)
    print("txt_rt: %s; %d sources" % (", ".join("%s %d" % kv for kv in stat.items()), len(srcs.specs)), file=sys.stderr)
    for what, miss in LIT:
        print("txt_rt: not from the disc: %s: %r" % (what, miss), file=sys.stderr)
    return {"srcs": srcs.specs, "files": files}


def main():
    with contextlib.redirect_stdout(sys.stderr):
        out = make()
    json.dump(out, sys.stdout)


if __name__ == "__main__":
    main()
