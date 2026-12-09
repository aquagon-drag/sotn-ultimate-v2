#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""The release side of the builder's txt_rt converter (src/txt_rt.ts): where
each byte of SD/TXT_RT.BIN (the RT text pack) and of ST/LIB/LIB.BIN's
mod_lib_rt.h strings that carries the retranslation comes from on the
player's patched Japanese disc, so the patch carries none of them.

Prints JSON {"files": {disc path: recipe}} (the rest goes to stderr), a
recipe:
  srcs:  [file, enc, off, n, to]: n bytes at off in the JP disc's file;
         enc "8" / "12" / "12l": that run decoded (text_rt.Jp's ENC8 /
         ENC12, 0x01 a new line; "12l": lib_enc12, codes 2-0x1F left out),
         renamed (rt_names), then encoded to "s" (to_s) or "b"
         (to_bios), the characters an encoding lacks left out; "raw": the
         bytes as they are; "adv": rt_font8's advances (text_rt.rt8_table)
  runs:  [file offset, src, offset in the src's bytes, n]; src -1: chunk
         [chunk start, -1, chunk, 2]'s checksum
  csums: per chunk [start, size, the sum of its payload's other words]
         (none for LIB.BIN)
  md5:   of the file
What stays in the patch: the chunk headers and pointers, rt_font.c /
rt_ext.c's code, the US / mod text the pack keeps or puts back, the
project's own wording (overrides, FIT_TEXT, the Saturn names), the spaces
and pen bytes that centre text, and the script codes around the endings'
text. Each byte of the retranslation's text that has a source here comes
from the disc (stderr lists the text bytes that did not)."""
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


def lenient(text, to):
    f = T.to_s if to == "s" else T.to_bios
    out = b""
    for ch in text:
        try:
            out += f(ch)
        except AssertionError:
            pass
    return out


class Srcs:
    def __init__(self, files, jd):
        self.files, self.jd = files, jd
        self.specs, self.data, self.idx = [], [], {}

    def bytes_of(self, spec):
        f, enc, o, n, to = spec
        d = self.files[f]
        if enc == "raw":
            return d[o:o + n]
        if enc == "adv":
            return bytes(x for _, x in T.rt8_table())
        return lenient(decode(self.jd, d, o, n, enc), to)

    def add(self, spec):
        key = tuple(spec)
        if key not in self.idx:
            self.idx[key] = len(self.specs)
            self.specs.append(list(spec))
            self.data.append(self.bytes_of(spec))
        return self.idx[key]


def str_len(d, off, enc):
    e = off
    while d[e] != 0 and not (enc == 8 and d[e] == 0xFF):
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
            at, enc = T.JP_EQUIP[0] + j * 0x34 + (0 if nm else 4), 8 if nm else 12
    elif t == "acc" and i < 90:
        at, enc = T.JP_ACC[0] + i * 0x20 + (0 if nm else 4), 8 if nm else 12
    elif t == "relic" and i < 30:
        at, enc = T.JP_RELIC[0] + i * 0x10 + (0 if nm else 4), 12
    elif t == "spell" and f != "combo":
        at, enc = T.JP_SPELL[0] + i * 0x1C + (0 if nm else 8), 12
    elif t == "enemy" and i < 400:
        at, enc = T.JP_ENEMY[0] + i * 0x28, 8
    elif t == "menu" and i not in T.MENU_KEEP:
        if i < 85:
            at, enc = T.JP_MENU[0] + 4 * i, 8
        elif T.MENU_US_ONLY.get(i):
            at, enc = T.JP_HELP + 4 * T.MENU_US_ONLY[i][0], 12
    elif t == "help":
        at, enc = T.JP_HELP + 4 * i, 12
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


def sel_runs(b, jd):
    """(offset, n) of each text run of the patched SEL's voiced script
    lines (rt_script.rt_segments' scan)"""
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
    return sorted(runs)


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


def merge(runs):
    out = []
    for x, s, o, n in sorted(set(map(tuple, runs))):
        r = out[-1] if out else None
        if r and r[1] == s and r[0] + r[3] == x and r[2] + r[3] == o:
            r[3] += n
        else:
            assert not r or r[0] + r[3] <= x, "overlapping runs at 0x%X" % x
            out.append([x, s, o, n])
    return out


def header_arrays(path):
    """{name: [bytes]} of a generated header's string arrays"""
    out = {}
    src = open(path, encoding="latin1").read()
    for m in re.finditer(r"static const char\* const (\w+)\[\] = \{(.*?)\};", src, re.S):
        out[m[1]] = [re.sub(r"\\([0-7]{3})", lambda x: chr(int(x[1], 8)), s).encode("latin1")
                     for s in re.findall(r'"((?:[^"\\]|\\[0-7]{3})*)"', m[2])]
    return out


def lib_recipe():
    """ST/LIB/LIB.BIN: text_rt.lib_rt's descriptions, menu words and Tactics
    names (mod_lib_rt.h; the Saturn monsters' and the sound titles are the
    project's)"""
    data = open(os.path.join(TP.BUILD, "LIB.BIN"), "rb").read()
    jl = open(T.JP_LIB, "rb").read()
    us = open(T.US_LIB, "rb").read()
    files = {DRA: open(T.JP_DRA, "rb").read(), LIB: jl}
    jd = T.Jp(files[DRA])
    srcs = Srcs(files, jd)
    arr = header_arrays(T.LIB_HEADER)
    u32 = lambda o: struct.unpack_from("<I", jl, o)[0] - T.LIB_BASE  # noqa: E731

    def to0(o):
        return jl.index(b"\0", o) - o
    je = struct.unpack_from("<%dH" % T.LIB_ENEMIES, jl, T.LIB_ENEMY_TAB)
    ue = struct.unpack_from("<%dH" % T.LIB_ENEMIES, us, T.LIB_ENEMY_TAB)
    items = []
    for b, e in enumerate(ue):
        o = u32(T.LIB_DESC_TAB + 4 * je.index(e))
        items.append(("desc %d" % b, "g_ModLibRtDesc", b, [LIB, "12l", o, to0(o), "b"]))
    for k, j in enumerate(T.LIB_MENU_FROM_JP):
        o = u32(T.LIB_JP_MENU[0] + 4 * j)
        items.append(("menu %d" % k, "g_ModLibRtMenu", k, [LIB, "12l", o, to0(o), "b"]))
    for k in range(T.LIB_JP_TACTICS[1]):
        o = u32(T.LIB_JP_TACTICS[0] + 4 * k)
        items.append(("tactics %d" % k, "g_ModLibRtTactics", k, [LIB, "8", o, to0(o), "s"]))
    # each array: its pointers, in the built file (every row where it points)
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
    prov, got = {}, 0  # (the compiler shares string tails: a byte's first source)
    for what, name, k, spec in items:
        row = arr[name][k]
        pieces = align(row, [srcs.bytes_of(spec)])
        at = [where[name][k]]
        cov = bytearray(len(row))
        for p, _, o, n in pieces:
            sk = srcs.add(spec)
            for j in range(n):
                prov.setdefault(at[0] + p + j, (sk, o + j))
            cov[p:p + n] = bytes([1]) * n
        miss = bytes(c for c, v in zip(row, cov) if not v)
        if re.search(rb"[A-Za-z]{3}", miss):
            print("txt_rt: not from the disc: LIB %s: %r" % (what, miss), file=sys.stderr)
    runs = merge([x, s, o, 1] for x, (s, o) in prov.items())
    got = len(prov)
    assert all(data[x] == srcs.data[s][o] for x, (s, o) in prov.items())
    print("txt_rt: LIB.BIN %d bytes from the patched JP disc, %d runs, %d sources"
          % (got, len(runs), len(srcs.specs)), file=sys.stderr)
    return {"md5": hashlib.md5(data).hexdigest(), "srcs": srcs.specs, "runs": runs, "csums": []}


def make():
    d = TP.c_defines()
    syms = TP.dra_symbols()
    ram = TP.Ram(TP.dra_image(os.path.join(TP.BUILD, "DRA.BIN"), syms), syms["g_ModDub"])
    packs, rt_packs, info = TP.all_packs(ram, syms, d)
    assert info, "txt_rt_recipe: no retranslation in this build"
    rt_chunks = TP.encode_chunks(rt_packs, d, lambda c: d["MOD_TEXT_CHUNK_LEN"], "8 chunks")
    F = TP.rt_file(rt_chunks, TP.rt_layout(d, TP.rt_lba())[0])
    assert F == open(TP.RT_FILE, "rb").read(), "txt_rt_recipe: %s is not this build's" % TP.RT_FILE
    files = {DRA: open(T.JP_DRA, "rb").read(), SEL: open(T.JP_SEL, "rb").read()}
    jd = T.Jp(files[DRA])
    srcs = Srcs(files, jd)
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
    prov = {}  # RAM address -> (src, offset)
    lit = []  # (what, the text bytes no source gave)
    stat = {}

    def mark(addr, data, corpus, what, specs):
        got = bytes(F[where[addr + k]] for k in range(len(data)))
        assert got == data, (what, got, data)
        cov = bytearray(len(data))
        for p, k, o, n in align(data, corpus):
            s = srcs.add(specs[k])
            for j in range(n):
                prov.setdefault(addr + p + j, (s, o + j))
                cov[p + j] = 1
        miss = bytes(c for c, v in zip(data, cov) if not v)
        stat[what.split(" ")[0]] = stat.get(what.split(" ")[0], 0) + sum(cov)
        return miss

    for e in info["ents"]:
        if e.new is None or e.new == e.us:
            continue
        so = src_of(e, jd)
        if so is None:
            continue
        off, enc = so
        spec = [DRA, str(enc), off, str_len(files[DRA], off, enc), "s" if e.kind == "s" else "b"]
        miss = mark(slot[e.slot], e.new, [srcs.bytes_of(spec)], "string " + e.key().replace("\t", " "), [spec])
        if miss.strip(b"\x00 ") and not e.action.startswith("override text"):
            lit.append((e.key().replace("\t", " ") + " " + e.action, miss))
    for i, r in enumerate(info["saves"]):
        addr, new = r[0], r[3]
        if new is None:
            continue
        off = jd.u32(T.JP_SAVEMSG[0] + 4 * T.SAVEMSG[i][1]) - T.DRA_BASE
        spec = [DRA, "12", off, str_len(files[DRA], off, 12), "b"]
        miss = mark(addr, new.rstrip(b"\x00"), [srcs.bytes_of(spec)], "save %d" % i, [spec])
        if miss.strip(b"\x00 ") and miss[0] >= 0x20:
            lit.append(("save %d" % i, miss))
    a, blob = info["font"]
    fs = TP.dra_symbols(os.path.join(TP.RTFONT, "rtfont.elf"))
    widths, glyphs = T.rt_font()
    for addr, spec in ((fs["g_ModRtW"], [DRA, "raw", T.JP_FONT_W, len(widths), ""]),
                       (fs["g_ModRtGlyph"], [DRA, "raw", T.JP_FONT, len(glyphs), ""]),
                       (fs["g_ModRtW8"], [DRA, "adv", 0, 0, ""])):
        data = srcs.bytes_of(spec)
        mark(addr, data, [data], "font", [spec])
    if info["ext"]:
        a, blob = info["ext"]
        c = d["MOD_RT_EXT_COPY"]
        script = blob[c - a + 8:]
        specs = [[SEL, "12", o, n, "b"] for o, n in sel_runs(files[SEL], jd)]
        corpus = [srcs.bytes_of(s) for s in specs]
        miss = mark(c + 8, script, corpus, "endings", specs)
        if re.search(rb"[A-Za-z]{3}", miss):
            lit.append(("endings", miss))
        print("txt_rt: endings' copy %d bytes, %d from %d text runs of the patched SEL"
              % (len(script), len(script) - len(miss), len(specs)), file=sys.stderr)
    # the runs, in file order
    runs = []
    for x, dst, n in sorted(copies):
        for k in range(n):
            pv = prov.get(dst + k)
            if pv is None:
                continue
            s, o = pv
            assert F[x + k] == srcs.data[s][o]
            r = runs[-1] if runs else None
            if r and r[0] + r[3] == x + k and r[1] == s and r[2] + r[3] == o:
                r[3] += 1
            else:
                runs.append([x + k, s, o, 1])
    tmpl = bytearray(F)
    for x, _, _, n in runs:
        tmpl[x:x + n] = bytes(n)
    csums = []
    for ci, (st, size) in enumerate(chunks):
        base = sum(struct.unpack_from("<%dH" % ((size - 8) // 2), tmpl, st + 8)) & 0xFFFF
        csums.append([st, size, base])
        runs.append([st + 6, -1, ci, 2])
    for x, s, o, n in runs:
        if s < 0:
            continue
        ci = next(i for i, (st, size) in enumerate(chunks) if st + 8 <= x and x + n <= st + size)
        csums[ci][2] = (csums[ci][2] + sum(srcs.data[s][o + j] << (8 * ((x + j) & 1)) for j in range(n))) & 0xFFFF
    for ci, (st, size) in enumerate(chunks):
        assert csums[ci][2] == struct.unpack_from("<H", F, st + 6)[0], "chunk %d checksum" % ci
        csums[ci][2] = (csums[ci][2] - sum(srcs.data[s][o + j] << (8 * ((x + j) & 1)) for x, s, o, n in runs
                                           if s >= 0 and st <= x < st + size for j in range(n))) & 0xFFFF
    total = sum(n for _, s, _, n in runs if s >= 0)
    print("txt_rt: %d of %d file bytes from the patched JP disc (%s), %d runs, %d sources"
          % (total, len(F), ", ".join("%s %d" % kv for kv in sorted(stat.items())), len(runs), len(srcs.specs)),
          file=sys.stderr)
    for what, miss in lit:
        print("txt_rt: not from the disc: %s: %r" % (what, miss), file=sys.stderr)
    return {"md5": hashlib.md5(F).hexdigest(), "srcs": srcs.specs, "runs": runs, "csums": csums}


def main():
    with contextlib.redirect_stdout(sys.stderr):
        out = {"files": {"SD/TXT_RT.BIN": make(), LIB: lib_recipe()}}
    json.dump(out, sys.stdout)


if __name__ == "__main__":
    main()
