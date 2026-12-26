#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""SOTN Ultimate add-on: area name banners the other discs have none of, in
their own lettering: the inverted castle's, and the Saturn's Garden and
Prison (both castles), for Script = Retrans and PSP (gen_banner_rt.py writes
them; Script = PS1 has inv_names.py's).

Set at build time from the letters of the banners the player's discs do have
(the fan retranslation's blackletter, in Title Case; the PSP's swash italic) and of their
prologue title cards. No disc data here: the few letters neither has are
stored as the pixels drawn for them (Gerardo's go-ahead 2026-12-23), "="
standing for "the pixel of that other letter" (Retrans D and H over the P, I
over the L, W over the U, G and T over the C, Q over the O; PSP B and D over the R, H and F over the K, P the R without its
leg; S and the hyphen are drawn whole).

A letter: {(x, y): 1-15}, y 0 on the baseline's row."""

# stage key -> (its source, relative to the repository; Retrans; PSP; drum)
G = "mods/sotn-ultimate/src/garden/"
P = "mods/sotn-ultimate/src/prison/"
NAMES = {
    "rno0": ("src/st/rno0", "Raw Ore Gallery", "Black Marble Gallery", 0),
    "rno1": ("src/st/rno1", "Outer Wall - Netherworld", "Reverse Outer Wall", 0),
    "rlib": ("src/st/rlib", "Forbidden Library", "Forbidden Library", 0),
    "rcat": ("src/st/rcat", "Floating Graveyard", "Floating Catacombs", 0),
    "rno2": ("src/st/rno2", "Death Wing Chambers", "Death Wing's Lair", 0),
    "rchi": ("src/st/rchi", "Caverns", "Reverse Mine", 1),
    "rdai": ("src/st/rdai", "Heretic Chapel", "Anti-Chapel", 0),
    "rno4": ("src/st/rno4", "Overhead River", "Reverse Caverns", 0),
    "rare": ("src/st/rare", "Inverted Colosseum", "Reverse Colosseum", 0),
    "rtop": ("src/st/rtop", "Inverted Top Floor", "Reverse Keep", 0),
    "rnz0": ("src/st/rnz0", "Sorcery Laboratory", "Necromancy Laboratory", 1),
    "rnz1": ("src/st/rnz1", "Reverse Clock Tower", "Reverse Clock Tower", 0),
    "gdn": (G + "gdn", "Underground Garden", "Underground Garden", 0),
    "rgdn": (G + "rgdn", "Hell Garden", "Hell Garden", 0),
    "prs": (P + "prs", "Cursed Prison", "Cursed Prison", 0),
    "rprs": (P + "rprs", "Soul Prison", "Soul Prison", 0),
}
# its art goes to the resident module's language area (src/banners/
# banner_lang.c): the overlay has little room
LANG = ("rno4",)
# the normal castle's Retrans banners set again in Title Case, as the menus'
# area names (Gerardo, 2026-12-23; the patch's: "Marble corridor"), the Outer
# Wall's without its underline. The one-word ones keep the patch's picture.
RT_TITLE = {
    "chi": "Path to the Catacomb", "lib": "Long Library",
    "no1": "Outer Wall - Cliff", "no2": "Olrox's Quarters",
    "nz0": "Alchemy Laboratory", "nz1": "Clock Tower",
    "no0": "Marble Corridor", "no4": "Underground River",
    "top": "Castle's Top Floor",
}


def _rows(blk):
    return [blk[y * 128:y * 128 + 128] for y in range(128)]


def _cut(img, x0, x1, y0, y1, base):
    """the ink of columns x0-x1 (and their faint edges), rows y0-y1"""
    return {(x - x0, y - base): img[y][x] for y in range(y0, y1 + 1)
            for x in range(max(x0 - 1, 0), min(x1 + 2, len(img[0]))) if img[y][x]}


def _over(text, top, base, dx=0):
    """a drawn letter: hex digits, "." empty, "=" base's pixel"""
    out = {}
    for y, line in enumerate(text.split()):
        for x, c in enumerate(line):
            if c != ".":
                out[(x, y + top)] = base[(x + dx, y + top)] if c == "=" else int(c, 16)
    return out


# ---------------------------------------------------------------------------
# the retranslation's
def _scaled(g, s):
    """grown by s about the baseline (8x8 samples a pixel), then crisper:
    the title card and three banners have the same letters a size smaller"""
    out = {}
    xs, ys = [k[0] for k in g], [k[1] for k in g]
    for y in range(int(min(ys) * s) - 2, int((max(ys) + 1) * s) + 3):
        for x in range(int(min(xs) * s) - 2, int((max(xs) + 1) * s) + 3):
            a = 0
            for j in range(8):
                for i in range(8):
                    a += g.get((int((x + (i + .5) / 8) / s // 1),
                                int(((y - 1 + (j + .5) / 8) / s + 1) // 1)), 0)
            if a / 64 >= .8:
                v = (min(15, round(a / 64 * 1.08)) - 2.2) * 1.4
                if v >= .6:
                    out[(x, y)] = min(15, round(v))
    return out


# letter: its banner, first and last column, first and last row, baseline
RT_CUT = {
    "L": ("lib", 18, 28, 13, 26, 25), "n": ("lib", 39, 45, 15, 26, 25),
    "g": ("lib", 48, 54, 15, 28, 25), "b": ("lib", 73, 79, 13, 26, 25),
    "y": ("lib", 103, 109, 15, 28, 25), "C": ("are", 25, 35, 14, 27, 26),
    "s": ("are", 58, 64, 16, 26, 26), "u": ("are", 81, 88, 17, 27, 26),
    "m": ("are", 90, 101, 17, 27, 26), "e": ("are", 74, 79, 17, 27, 26),
    "a": ("cat", 41, 47, 13, 24, 23), "t": ("cat", 49, 53, 12, 24, 23),
    "c": ("cat", 63, 67, 13, 24, 23), "h": ("dai", 52, 58, 12, 26, 24),
    "p": ("dai", 68, 74, 14, 27, 24), "l": ("dai", 83, 86, 11, 25, 24),
    "P": ("chi", 32, 44, 14, 29, 26), "i": ("dre", 41, 43, 12, 25, 24),
    "r": ("dre", 89, 94, 14, 25, 24), "O": ("no1", 5, 17, 10, 23, 22),
    "w": ("no1", 55, 65, 10, 23, 22), "f": ("no1", 109, 113, 10, 23, 22),
    "-": ("no1", 88, 91, 16, 19, 22), "d": ("no0", 100, 106, 13, 26, 25),
    "o": ("no0", 73, 79, 15, 26, 25), "M": ("no0", 6, 23, 13, 27, 25),
    "A": ("nz0", 50, 61, 12, 25, 24), "N": ("dre", 24, 38, 12, 26, 24),
    "x": ("no2", 37, 44, 13, 23, 22), "'": ("no2", 47, 49, 10, 15, 22),
}
RT_SMALL = {
    "v": ("no4", 103, 108, 12, 23, 22), "U": ("no4", 6, 17, 11, 23, 22),
    "k": ("nz1", 53, 58, 12, 24, 23), "F": ("st0", 23, 35, 1, 14, 12),
    "S": ("st0", 64, 75, 1, 13, 12), "R": ("st0", 13, 23, 21, 33, 32),
}
RT_DRAWN = {  # over: letter, dx
    "D": ("P", 0, """.=E==318E4.... 2=DF98BF==D3.. ...====.====C1 ...====...E=F6
        ..=====..3A=FA .======..3.EFC =======..3.EFD ..=====..3.EFC
        ...====..3.EF9 ...====..2B=F4 ..=====...E=9. ..A==FE72AFB1.
        .A84CFFFF=E8.. .....3=984...."""),
    "H": ("P", 0, """.=E==318E4... 2=DF98BF==5.. ...====.=4... ...====......
        ..=====.5C5.. .======9FFFB1 ======DC.4F=B ..=====...F=D
        ...====...E== ...====...E== ..=====...E=C ..A==FE7..EFA
        .A84CFE9..FE4 .......1.5F8. ........4F7.. .......1A4..."""),
    "I": ("L", -2, """...1AEA=658B6 ..=========.. ..=..=====... .....4=F5....
        ...4.F=E5.... ....=D=F5.... ...====F5.... ....5D=F5....
        .....D=F5.... .....CFF5.... .....DFE2.... .4B9.4E=A....
        4FFFFB6B5.... ..3784......."""),
    "W": ("U", -1, """..====.....2A2.... .=======.3.BFE51.. .========CF==FFB2.
        .=..=====.AF9.AFFB ...======.AFA..CFE ..=======.AFA..8FE
        ..=======.AFA..6FE ..=======.AFA..6FE ..=======.AFA..6FE
        ..=======.AFA..8FB ..=======.BFA..CF3 ...======FFF=8CF8.
        ....======.C=FF8.. ......34....34...."""),
    "G": ("C", 0, """......===... ...=.======. ..========.. .======..... ==.====..5..
        ==.====.5FB4 ==.====6CFFA ==.====..EF5 =====.=..EE. ====..=..EE.
        =====.=..EE. .=========C. ..========.. ....====...."""),
    "Q": ("O", 0, """.....=====.... ....========.. ..===========. .======..====.
        =======...===. ==.=========== ==.====....==. ==.==========.
        ==.==.=...===. =====.=...==.. ====..=..==... .========B3...
        .=======DFFA1. ....==..2.9FFB ...........4B4"""),
    "T": ("C", 0, """...3BFC4..19C ..3FFF==CCFF5 ..B8.2AFFFB4. .=3.3C48.21..
        ==.====...... ==.====...... ==.====...... ==.====......
        =====.=...... ====..=...... =====.=..===. .==========..
        ..========... ....====....."""),
}


def rt_font(art, card):
    """art: stage -> the decompressed banner; card: the title card"""
    img = {s: _rows(b)[:39] for s, b in art.items()}
    img["chi"] = [_rows(art["chi"])[y][:120] for y in range(39)]
    img["st0"] = _rows(card)
    F = {c: _cut(img[v[0]], *v[1:]) for c, v in RT_CUT.items()}
    for c, v in RT_SMALL.items():
        F[c] = _scaled(_cut(img[v[0]], *v[1:]), 14 / 12.4)
    for c, (b, dx, text) in RT_DRAWN.items():
        F[c] = _over(text, -12, F[b], dx)
    return F


def rt_line(F, text):
    """one free column between letters, eight between words"""
    out, x = {}, 0
    for ch in text:
        if ch == " ":
            x += 7
            continue
        ink = [k[0] for k, v in F[ch].items() if v > 3]
        a, b = min(ink), max(ink)
        for (i, y), v in F[ch].items():
            k = (x + i - a, y)
            out[k] = max(out.get(k, 0), v)
        x += b - a + 2 - {"I": 3, "T": 2}.get(ch, 0)  # (their flags overhang)
    return out


def rt_strip(F, text, w, h):
    """a w x h picture of the name, centred (the US banner's window)"""
    o = rt_line(F, text)
    a, b = min(k[0] for k in o), max(k[0] for k in o)
    out = [[0] * w for _ in range(h)]
    for (x, y), v in o.items():
        out[y + 25][x + (w - (b - a + 1)) // 2 - a] = v
    return out


def rt_banner(F, text, drum):
    """two halves of 39 rows, at rows 0 and 40: 128 columns each (the wide
    shutter), or 120 (the drum: columns 0-119 and 8-127)"""
    w = 120 if drum else 128
    o = rt_line(F, text)
    a, b = min(k[0] for k in o), max(k[0] for k in o)
    off = w - (b - a + 1) // 2 - a
    assert b - a + 1 <= 2 * w, text
    out = [0] * 0x4000
    for (x, y), v in o.items():
        x, y = x + off, y + 25
        assert 0 <= y < 39, text
        out[(y * 128 + x) if x < w else ((40 + y) * 128 + x - w + 128 - w)] = v
    return out


# ---------------------------------------------------------------------------
# the PSP's
PSP_TEXT = {  # the banners cut by connected shape: the ink level that
    # separates them, the letters
    "are": (1, "Colosseum"), "cat": (1, "Catacombs"), "dai": (1, "RoyalChapel"),
    "no1": (1, "OuterWall"), "nz0": (1, "AlchemyLaboratory"), "no0": (1, "MarbleGallery"),
    "no4": (1, "UndergroundCaverns"), "top": (1, "CastleKeep"),
    "dre": (7, "Nightmare"), "nz1": (7, "ClockTower"),
}
PSP_BASE = 19
PSP_DRAWN = {
    "B": ("R", """.....==========... ...====....======. .====.........===.
        .===.=====....==== ===..=====....==== ====.====....====.
        ====.====..======. .===.===========.. .....===...7=FFFB.
        ....====......CFFB ....====......7FFF ....C==7......7FFC
        ...7==F......7FFF7 ...C=FFF....===F7. ...=C.7CFFFFFFC7.."""),
    "D": ("R", """.....========FCB.... ...====....=7C==FC.. .====..........7=FF7
        .===.=====......BFFC ===..=====......7FFF ====.====.......7FFF
        ====.====.......=FFF .===.===........BFFC .....===........CFF7
        ....====.......7FFF. ....====.......FFF7. ....===7.....=FFF7..
        ...7===....7C=FC.... ...C=FFCCFFFFC7..... ...=CCFFFCB7........"""),
    "H": ("K", """...============...7===FFF7 ..============......BFFFC.
        .====....===........FFC... ====.....===.......7FFB...
        ====.....===.......BFF7... .======.===7.......CFF....
        ........======FFFFFFFC.... ........===CCCCCCCFFF7....
        .......====.......CFF..... .......===........FFC.....
        .......====......7FFB..... ......=====......CFFFF7...
        .....=====................ ....====.................. .....=...................."""),
    "F": ("K", """...===========FF====C ..===========CCCC===7 .====....===.....7=C.
        ====.....===......7.. ====.....===..7C..... .======.===7..=F.....
        ........======FC..... ........===CCCFB..... .......====...=7.....
        .......===........... .......====.......... ......=====..........
        .....=====........... ....====............. .....=..............."""),
    "S": (None, """......7CFFFFCB7FC ....7FFFB7..7CFFB ....FFF7......FF7
        ....FFF7......C7. ....CFFFC7....... .....CFFFFFC7.... .......7CFFFFF7..
        ..........7CFFFC. ..7FFB......7FFF. .7FFB........FFF. .FFF.........FFC.
        .FFF7.......CFF7. ..CFFC7...7FFF7.. ...7CFFFFFFC7...."""),
}


def _shapes(img, level):
    seen, out = set(), []
    for x in range(len(img[0])):
        for y in range(len(img)):
            if img[y][x] > level and (x, y) not in seen:
                todo, pts = [(x, y)], set()
                seen.add((x, y))
                while todo:
                    a, b = todo.pop()
                    pts.add((a, b))
                    for c in (a - 1, a, a + 1):
                        for e in (b - 1, b, b + 1):
                            if (0 <= c < len(img[0]) and 0 <= e < len(img) and
                                    (c, e) not in seen and img[e][c] > level):
                                seen.add((c, e))
                                todo.append((c, e))
                out.append(pts)
    return out


def _letters(shapes):
    """dots and specks joined to the nearest letter, left to right by body"""
    big = [p for p in shapes if len(p) > 14]
    for p in shapes:
        if len(p) <= 14:
            cx = sum(a for a, _ in p) / len(p)
            min(big, key=lambda q: min(abs(a - cx) for a, _ in q)).update(p)
    return sorted(big, key=lambda p: min(a for a, b in p if 11 <= b <= 20))


def _psp_letter(img, pts, others):
    """the shape with its faint edge, from column 0"""
    g = {p: img[p[1]][p[0]] for p in pts}
    for x, y in pts:
        for c in (x - 1, x, x + 1):
            for e in (y - 1, y, y + 1):
                if (0 <= c < len(img[0]) and 0 <= e < len(img) and img[e][c] and
                        (c, e) not in g and not any((c, e) in q for q in others)):
                    g[(c, e)] = img[e][c]
    a = min(k[0] for k in g)
    return {(x - a, y - PSP_BASE): v for (x, y), v in g.items()}


def psp_font(art):
    F = {}

    def strip(s):
        r = _rows(art[s])
        return [r[y] + r[32 + y] for y in range(32)]
    for s, (level, text) in PSP_TEXT.items():
        img = strip(s)
        ps = _letters(_shapes(img, level))
        assert len(ps) == len(text), (s, len(ps))
        for ch, p in zip(text, ps):
            if ch not in F:
                F[ch] = _psp_letter(img, p, [q for q in ps if q is not p])
    img = strip("no2")
    ps = [p for p in _shapes(img, 1) if min(b for _, b in p) == 4]
    F["'"] = _psp_letter(img, ps[0], [])
    F["P"] = {k: v for k, v in F["R"].items()
              if k[1] <= -4 or k[0] <= (8 if k[1] <= -1 else 7 if k[1] == 0 else 6)}
    F["-"] = _over(".7FFFFFFC .CFFFFFF7", -5, {})
    for c, (b, text) in PSP_DRAWN.items():
        F[c] = _over(text, -11, F.get(b))
    return F


def _gap(g, h):
    """the fewest free columns between two placed letters, rows within 1"""
    R, L = {}, {}
    for x, y in g:
        R[y] = max(R.get(y, x), x)
    for x, y in h:
        L[y] = min(L.get(y, x), x)
    return min([L[y + d] - R[y] - 1 for y in R for d in (-1, 0, 1) if y + d in L])


def psp_line(F, text):
    """spaced as the PSP's own: two free columns, nine between words"""
    out, prev, last, word = {}, None, "", False
    for ch in text:
        if ch == " ":
            word = True
            continue
        g = F[ch]
        if prev is not None:
            if ch == "'":  # (above the x-height: by its column)
                k = max(x for x, _ in prev) + 3 - min(x for x, _ in g)
            elif last == "'":
                k = min(x for x, _ in prev) + 2 - min(x for x, _ in g)
            else:
                k = (9 if word else 2) - _gap(prev, g)
            g = {(x + k, y): v for (x, y), v in g.items()}
        for p, v in g.items():
            out[p] = max(out.get(p, 0), v)
        prev, last, word = g, ch, False
    return out


def psp_banner(F, text, drum):
    """two 128x32 halves, resampled as gen_banner_rt.py psp_art: 75% of the
    width for a 4:3 screen, 125% of the height (the drum draws at 87.5% /
    125% itself)"""
    o = psp_line(F, text)
    sx, sy = (0.75 / 0.875, 1.0) if drum else (0.75, 1.25)
    xs, ys = [k[0] for k in o], [k[1] for k in o]
    cx = (min(xs) + max(xs) + 1) / 2
    cy = (-11 + 3 + 1) / 2  # (the capitals' middle, for every name alike)
    assert (max(xs) - min(xs) + 1) * sx <= 250, text
    out = [0] * 0x4000
    for y in range(32):
        for x in range(256):
            a = 0
            for j in range(4):
                for i in range(4):
                    a += o.get((int((cx + (x + (i + .5) / 4 - 128) / sx) // 1),
                                int((cy + (y + (j + .5) / 4 - 16) / sy) // 1)), 0)
            v = (a + 8) // 16
            if v:
                out[(y + (32 if x >= 128 else 0)) * 128 + (x & 127)] = v
    return out
