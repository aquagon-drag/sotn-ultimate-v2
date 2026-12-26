#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Area-name banners under Script = Retrans and PSP (src/st/mod_stage_name_rt.h).

The fan retranslation (romhacking.net #1427) redrew the banner of every area
that has one as English blackletter art. Its pictures are copied only from the
builder's own patched Japanese disc (disks/jpre/ST/<S>/<S>.BIN, extracted like
disks/us), never committed: each stage's compressed 128x128 4bpp block for
VRAM 256,64 (the block the US banner art also uses, tpage 17) is located
through the overlay's graphics banks and checked against the hash of the
patched picture below. Names of several words are set again in Title Case
from the pictures' own letters (inv_banners.py RT_TITLE).

Script = PSP uses the PSP's own banners, copied the same way from the
builder's PSP disc (disks/psp/PSPBIN/<s>.bin, the US PSP release): the
overlay's one-entry banner table {compressed, 256,64, 128x128, data, end}
gives the data's address (file offset = address - 0x091CBF80).

The PSP pictures (two 128x32 halves of one 256x32 name) have letters about
half again as wide as the PS1's: drawn at the PSP code's own scale they look
flat on a 4:3 screen. They are resampled here to 75% width and 125% height
(about the name's centre; for the drum, whose code already draws at 87.5% /
125%, only the rest of the width), then compressed again (encode()). CHI
(PSP_AS_IS) keeps the PSP's art: its name is already in a narrow font.

Writes src/st/<s>/mod_banner_rt.h for every stage listed (gitignored):
MOD_BANNER_RT / MOD_BANNER_PSP 1 and the compressed blocks, or 0 (no disc, or
a different one) so the stage keeps the US banner under that Script.
"""
import hashlib
import os
import struct

import inv_banners as inv

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../.."))
BASE = 0x80180000
LANG_H = os.path.join(ROOT, "build/us/mod/resident/banner_data.h")
XY, WH = 0x00400100, 0x00800080  # GFX_ENTRY(256, 64, 128, 128, ...)

PSP_BASE = 0x091CBF80

# stage: (source file, effect: 0 shutter, 1 drum, 2 the US banner's own
# (US_FX: no room for the others, the art laid out for it by us_layout),
# md5[:8] of the decompressed RT and PSP pictures)
STAGES = {
    "are": ("e_stage_name.c", 0, "7dafee53", "5e1239ce"),
    "cat": ("e_stage_name.c", 0, "ca0e610a", "b029a808"),
    "chi": ("en_stage_name.c", 1, "d89e1610", "3f26d692"),
    "dai": ("e_stage_name.c", 0, "8fa2d97a", "36bb995e"),
    "dre": ("e_stage_name.c", 0, "1f47139c", "8ca4edf6"),
    "lib": ("e_stage_name.c", 0, "42074c01", "51c26493"),
    "no1": ("e_stage_name.c", 0, "e4c7c75b", "b006dc70"),
    "no2": ("e_stage_name.c", 0, "72d22158", "d4915c93"),
    "nz0": ("e_stage_name.c", 1, "ed164dac", "ae25b9d5"),
    "nz1": ("e_stage_name.c", 0, "2e4a2896", "b4b931b5"),
    "no0": ("e_stage_name.c", 2, "6be08b1b", "e7e06128"),
    "no4": ("e_stage_name.c", 2, "ba6eb912", "8bcd8e62"),
    "top": ("e_stage_name.c", 0, "2f7550c1", "8895ffb6"),
}


def decompress(d, off):
    # DRA DecompressData (src/dra/4AEA4.c): 8 dictionary bytes, nibble ops
    dic = d[off:off + 8]
    rp = [(off + 8) * 2]
    out = []

    def rn():
        b = d[rp[0] >> 1]
        v = b & 15 if rp[0] & 1 else b >> 4
        rp[0] += 1
        return v
    while True:
        op = rn()
        if op == 0:
            a, b = rn(), rn()
            out += [0] * (a * 16 + b + 0x13)
        elif op == 1:
            out.append(rn())
        elif op == 2:
            out += [rn()] * 2
        elif op == 3:
            out += [rn(), rn()]
        elif op == 4:
            out += [rn(), rn(), rn()]
        elif op == 5:
            c, n = rn(), rn()
            out += [c] * (n + 3)
        elif op == 6:
            out += [0] * (rn() + 3)
        elif op <= 14:
            ch = dic[op - 7]
            if ch & 0xF0 == 0x20:
                out += [ch & 15] * 2
            elif ch & 0xF0 == 0x10:
                out.append(ch & 15)
            elif ch & 0xF0 == 0x60:
                out += [0] * ((ch & 15) + 3)
        else:
            return (out + [0] * 0x4000)[:0x4000], (rp[0] + 1) // 2 - off
        if len(out) > 0x8000:
            return None, 0


def find(d, want):
    def rd(a):
        return struct.unpack_from("<I", d, a - BASE)[0]
    tbl = rd(BASE + 0x24)
    for bi in range(64):
        bank = rd(tbl + 4 * bi)
        if not BASE <= bank < BASE + len(d) - 4:
            continue
        if rd(bank) != 4:  # GFX_BANK_COMPRESSED
            continue
        e = bank + 4
        for _ in range(64):
            if rd(e) == 0xFFFFFFFF:
                break
            if rd(e) == XY and rd(e + 4) == WH:
                off = rd(e + 8) - BASE
                blk, n = decompress(d, off)
                if blk and hashlib.md5(bytes(blk)).hexdigest()[:8] == want:
                    return d[off:off + n]
            e += 12
    return None


def find_psp(d, want):
    pat = struct.pack("<III", 4, XY, WH)
    i = d.find(pat)
    while i >= 0:
        ptr, end = struct.unpack_from("<II", d, i + 12)
        off = ptr - PSP_BASE
        if end == 0xFFFFFFFF and 0 < off < len(d):
            blk, n = decompress(d, off)
            if blk and hashlib.md5(bytes(blk)).hexdigest()[:8] == want:
                return d[off:off + n]
        i = d.find(pat, i + 1)
    return None


def encode(nib):
    """DecompressData's format (see decompress), from nibbles; no dictionary"""
    ops, i, n = [], 0, len(nib)
    while i < n:
        v, r = nib[i], 1
        while i + r < n and nib[i + r] == v:
            r += 1
        if v == 0 and r >= 19:
            k = min(r, 274)
            ops += [0, (k - 0x13) >> 4, (k - 0x13) & 15]
        elif v == 0 and r >= 3:
            k = min(r, 18)
            ops += [6, k - 3]
        elif r >= 3:
            k = min(r, 18)
            ops += [5, v, k - 3]
        elif r == 2:
            k = 2
            ops += [2, v]
        else:
            k = 1
            while k < 3 and i + k < n and not (i + k + 1 < n and nib[i + k] == nib[i + k + 1]):
                k += 1
            ops += [k + (1 if k > 1 else 0)] + nib[i:i + k]
        i += k
    ops.append(15)
    if len(ops) & 1:
        ops.append(0)
    return bytes(8) + bytes(ops[j] << 4 | ops[j + 1] for j in range(0, len(ops), 2))


def psp_rescale(blk, sx, sy):
    """the 256x32 name (VRAM rows 0-31 | rows 32-63) scaled by sx, sy about
    its centre, 4x4 supersampled (the CLUT is a brightness ramp)"""
    def L(x, y):
        if not (0 <= x < 256 and 0 <= y < 32):
            return 0
        return blk[(y + (32 if x >= 128 else 0)) * 128 + (x & 127)]
    ys = [y for y in range(32) for x in range(256) if L(x, y)]
    xs = [x for y in range(32) for x in range(256) if L(x, y)]
    cx, cy = (min(xs) + max(xs) + 1) / 2, (min(ys) + max(ys) + 1) / 2
    out = [0] * 0x4000
    for y in range(32):
        for x in range(256):
            acc = 0
            for j in range(4):
                for i in range(4):
                    px = cx + (x + (i + 0.5) / 4 - 128) / sx
                    py = cy + (y + (j + 0.5) / 4 - 16) / sy
                    acc += L(int(px // 1), int(py // 1))
            v = (acc + 8) // 16
            if v:
                out[(y + (32 if x >= 128 else 0)) * 128 + (x & 127)] = v
    return out


# stages whose PSP art is drawn as is (the drum's own 87.5% / 125%): CHI's
# name already uses the PSP's narrow font, so the 4:3 squeeze made it too thin
PSP_AS_IS = ("chi",)


def psp_art(data, drum, stage=""):
    if stage in PSP_AS_IS:
        return data
    blk, _ = decompress(data, 0)
    new = psp_rescale(blk, 0.75 / (0.875 if drum else 1), 1.0 if drum else 1.25)
    enc = encode(new)
    assert decompress(enc, 0)[0] == new, "encode"
    return enc


US_FX = 2
US_W, US_H = 232, 40  # the US banner: x 12-244, 40 rows, two 116-texel halves


def us_layout(img):
    """a US_W x US_H picture (rows of nibbles) -> the US banner's block: left
    half at u 4-119, v 0-39; right half at u 8-123, v 64-103
    (src/st/e_stage_name_us.h)"""
    out = [0] * 0x4000
    for y in range(US_H):
        for x in range(116):
            out[y * 128 + 4 + x] = img[y][x]
            out[(64 + y) * 128 + 8 + x] = img[y][116 + x]
    return out


def us_from_rt(data):
    """the retranslation's 128x39 picture (the JP banner, drawn 1:1),
    centred in the US window"""
    blk, _ = decompress(data, 0)
    img = [[0] * US_W for _ in range(US_H)]
    for y in range(39):
        for x in range(128):
            img[y][52 + x] = blk[y * 128 + x]
    return us_layout(img)


def us_from_psp(data, sx=0.75, sy=1.25):
    """the PSP's 256x32 name, resampled as psp_rescale (75% / 125%) into the
    US window, centred"""
    blk, _ = decompress(data, 0)
    def L(x, y):
        if not (0 <= x < 256 and 0 <= y < 32):
            return 0
        return blk[(y + (32 if x >= 128 else 0)) * 128 + (x & 127)]
    ys = [y for y in range(32) for x in range(256) if L(x, y)]
    xs = [x for y in range(32) for x in range(256) if L(x, y)]
    cx, cy = (min(xs) + max(xs) + 1) / 2, (min(ys) + max(ys) + 1) / 2
    img = [[0] * US_W for _ in range(US_H)]
    for y in range(US_H):
        for x in range(US_W):
            acc = 0
            for j in range(4):
                for i in range(4):
                    acc += L(int((cx + (x + (i + 0.5) / 4 - US_W / 2) / sx) // 1),
                             int((cy + (y + (j + 0.5) / 4 - US_H / 2) / sy) // 1))
            img[y][x] = (acc + 8) // 16
    assert not any(img[y][0] or img[y][US_W - 1] for y in range(US_H)), "PSP name wider than the US window"
    return us_layout(img)


def us_art(nib):
    enc = encode(nib)
    assert decompress(enc, 0)[0] == nib, "encode"
    return enc


def array(name, data):
    data += bytes(-len(data) % 4)
    out = ["static const u8 %s[] __attribute__((aligned(4))) = {" % name]
    for i in range(0, len(data), 16):
        out.append("    " + ", ".join("0x%02X" % b for b in data[i:i + 16]) + ",")
    return out + ["};"]


# ST0's prologue title card ("Final Stage"), the same VRAM block: md5[:8] of
# the decompressed RT / PSP pictures and of the PSP's 16-colour palette (just
# before its English picture, as in the EU build). The RT card uses the US
# card's palette (the patched disc keeps it); the PSP's colours have bit 15 set
# (alpha on PSP, semi-transparency on PS1, which the card's later steps turn
# on), so it is cleared to draw them opaque as on the PSP.
TCARD = ("d5ef53d5", "00e85610", "f54cafe8")


def card_art():
    """the retranslation's title card, decompressed (letters: inv_banners.py)"""
    p = os.path.join(ROOT, "disks/jpre/ST/ST0/ST0.BIN")
    rt = find(open(p, "rb").read(), TCARD[0]) if os.path.exists(p) else None
    return rt and decompress(rt, 0)[0]


def title_card():
    p = os.path.join(ROOT, "disks/jpre/ST/ST0/ST0.BIN")
    rt = find(open(p, "rb").read(), TCARD[0]) if os.path.exists(p) else None
    psp = pal = None
    p = os.path.join(ROOT, "disks/psp/PSPBIN/st0.bin")
    if os.path.exists(p):
        d = open(p, "rb").read()
        psp = find_psp(d, TCARD[1])
        if psp is not None:
            o = d.find(psp) - 0x40
            pal = d[o:o + 32]
            if hashlib.md5(pal).hexdigest()[:8] != TCARD[2]:
                psp = pal = None
    out = ["// generated by mods/sotn-ultimate/tools/gen_banner_rt.py: do not edit",
           "// (title card art from the builder's discs: not committed)",
           "#define MOD_TCARD_RT %d" % (rt is not None),
           "#define MOD_TCARD_PSP %d" % (psp is not None)]
    if rt is not None:
        out += array("g_ModTcardRtGfx", rt)
    if psp is not None:
        out += array("g_ModTcardPspGfx", psp)
        w = struct.unpack("<16H", pal)
        out += ["static const u16 g_ModTcardPspPal[16] __attribute__((aligned(4))) = {",
                "    " + ", ".join("0x%04X" % (c & 0x7FFF if c else 0) for c in w) + ",", "};"]
    dst = os.path.join(ROOT, "src/st/st0/mod_title_card.h")
    text = "\n".join(out) + "\n"
    if not os.path.exists(dst) or open(dst).read() != text:
        open(dst, "w").write(text)
    print("title card: retranslation %s, PSP %s" % (
        "yes" if rt is not None else "no", "yes" if psp is not None else "no"))


def write(dst, out):
    text = "\n".join(out) + "\n"
    if not os.path.exists(dst) or open(dst).read() != text:
        open(dst, "w").write(text)


def main():
    found, found_psp, lang, rows = [], [], [], []
    blocks, art, art_psp = {}, {}, {}
    for s, (src, drum, want, want_psp) in STAGES.items():
        S = s.upper()
        p = os.path.join(ROOT, "disks/jpre/ST", S, S + ".BIN")
        rt = find(open(p, "rb").read(), want) if os.path.exists(p) else None
        p = os.path.join(ROOT, "disks/psp/PSPBIN", s + ".bin")
        psp = find_psp(open(p, "rb").read(), want_psp) if os.path.exists(p) else None
        if rt is not None:
            art[s] = decompress(rt, 0)[0]
        if psp is not None:
            art_psp[s] = decompress(psp, 0)[0]
        blocks[s] = rt, psp
    # the discs' lettering, for the names set here (inv_banners.py)
    card = card_art()
    F = inv.rt_font(art, card) if len(art) == len(STAGES) and card else None
    Fp = inv.psp_font(art_psp) if len(art_psp) == len(STAGES) else None
    for s, (src, drum, want, want_psp) in STAGES.items():
        S = s.upper()
        rt, psp = blocks[s]
        title = F and inv.RT_TITLE.get(s)  # (Retrans: Title Case)
        out = ["// generated by mods/sotn-ultimate/tools/gen_banner_rt.py: do not edit",
               "// (banner art from the builder's discs: not committed)",
               "#define MOD_BANNER_DRUM %d" % (drum == 1),
               "#define MOD_BANNER_US_FX %d" % (drum == US_FX),
               # (two halves of 128 columns: long names)
               "#define MOD_BANNER_WIDE %d" % (bool(title) and not drum),
               "#define MOD_BANNER_RT %d" % (rt is not None),
               "#define MOD_BANNER_PSP %d" % (psp is not None)]
        if rt is not None:
            found.append(s)
            if drum == US_FX:
                pic = us_layout(inv.rt_strip(F, title, US_W, US_H)) if title else us_from_rt(rt)
                lang += array("g_Banner%sRt" % S, us_art(pic))
                rows.append("{STAGE_%s, MOD_FLAG2_SCRIPT_RETRANS, g_Banner%sRt}" % (S, S))
            else:
                if title:
                    rt = us_art(inv.rt_banner(F, title, drum))
                out += array("g_ModBannerRtGfx", rt)
        if psp is not None:
            found_psp.append(s)
            if drum == US_FX:
                lang += array("g_Banner%sPsp" % S, us_art(us_from_psp(psp)))
                rows.append("{STAGE_%s, MOD_FLAG2_SCRIPT_PSP, g_Banner%sPsp}" % (S, S))
            else:
                out += array("g_ModBannerPspGfx", psp_art(psp, drum, s))
        write(os.path.join(ROOT, "src/st", s, "mod_banner_rt.h"), out)
    # the areas the discs have no banner of (inv_banners.py)
    for s, (path, name, name_psp, drum) in inv.NAMES.items():
        S, wide = s.upper(), not drum
        out = ["// generated by mods/sotn-ultimate/tools/gen_banner_rt.py: do not edit",
               "// (set in the lettering of the builder's discs: not committed)",
               "#define MOD_BANNER_DRUM %d" % (not wide),
               "#define MOD_BANNER_WIDE %d" % wide,
               "#define MOD_BANNER_LANG %d" % (s in inv.LANG),
               "#define MOD_BANNER_RT %d" % (F is not None),
               "#define MOD_BANNER_PSP %d" % (Fp is not None)]
        for on, var, flag, pic in (
                (F, "Rt", "RETRANS", F and inv.rt_banner(F, name, drum)),
                (Fp, "Psp", "PSP", Fp and inv.psp_banner(Fp, name_psp, drum))):
            if on and s in inv.LANG:
                lang += array("g_Banner%s%s" % (S, var), us_art(pic))
                rows.append("{STAGE_%s, MOD_FLAG2_SCRIPT_%s, g_Banner%s%s}" % (S, flag, S, var))
            elif on:
                out += array("g_ModBanner%sGfx" % var, us_art(pic))
        write(os.path.join(ROOT, path, "mod_banner_rt.h"), out)
    print("banner art: %d names set in the retranslation's lettering, %d in the PSP's" % (
        len(inv.NAMES) if F else 0, len(inv.NAMES) if Fp else 0))
    # the US_FX stages' art: in the resident module's language area (their
    # overlays have no room; src/banners/banner_lang.c)
    out = ["// generated by mods/sotn-ultimate/tools/gen_banner_rt.py: do not edit"] + lang
    out += ["static const ModBannerArt g_BannerArt[] = {"] + ["    %s," % r for r in rows] + ["    {0, 0, NULL},", "};"]
    os.makedirs(os.path.dirname(LANG_H), exist_ok=True)
    open(LANG_H, "w").write("\n".join(out) + "\n")
    for what, got in (("the retranslation's", found), ("the PSP's", found_psp)):
        print("banner art: %d of %d stages with %s%s" % (
            len(got), len(STAGES), what, "" if len(got) == len(STAGES) else
            " (missing: %s)" % " ".join(s for s in STAGES if s not in got)))
    title_card()


if __name__ == "__main__":
    main()
